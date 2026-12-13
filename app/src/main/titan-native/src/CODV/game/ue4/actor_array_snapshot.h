#pragma once

#include "../../memory/base_rw.h"
#include "UE4Offsets.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <vector>

struct FActorArrayResult {
    uintptr_t ArrayPtr = 0;
    int Count = 0;
    size_t EntryStride = sizeof(uintptr_t);
    size_t ActorPtrOffset = 0;
};

struct FActorArrayReadStats {
    bool paged = false;
    bool retried_header = false;
    int error = 0;
};

namespace codv::actor_array {

// One request for pointer+count avoids combining two independently fetched
// headers during reallocation. The payload read is still checked against a
// second header; a remote game's array is not an atomic snapshot.
template <typename Read>
FActorArrayResult ReadHeader(Read&& read, uintptr_t net_driver) {
    using namespace UE4::Offsets;
    if (!Address::IsValid(net_driver)) return {};
    static_assert(UNetDriver::ActorsCount == UNetDriver::ActorsArray + sizeof(uintptr_t));
    unsigned char header[sizeof(uintptr_t) + sizeof(int32_t)]{};
    const uintptr_t address = net_driver + UNetDriver::ActorsArray;
    if (!read(address, header, sizeof(header))) {
        const size_t first = BaseRW::kPageSize - address % BaseRW::kPageSize;
        if (first >= sizeof(header) ||
            !read(address, header, first) ||
            !read(address + first, header + first, sizeof(header) - first)) return {};
    }
    FActorArrayResult result{};
    std::memcpy(&result.ArrayPtr, header, sizeof(uintptr_t));
    std::memcpy(&result.Count, header + sizeof(uintptr_t), sizeof(int32_t));
    if (!Address::IsValid(result.ArrayPtr) || result.Count < 2 ||
        result.Count > Limits::MaxActors) return {};
    result.EntryStride = UNetDriver::ActorEntryStride;
    result.ActorPtrOffset = UNetDriver::ActorPtrOffset;
    const size_t bytes = static_cast<size_t>(result.Count) * result.EntryStride;
    if (bytes > Address::UserMax - result.ArrayPtr) return {};
    return result;
}

template <typename Read>
bool ReadSnapshot(Read&& read, uintptr_t net_driver, FActorArrayResult& result,
                  std::vector<uint8_t>& entries, FActorArrayReadStats& stats) {
    stats = {};
    for (int attempt = 0; attempt < 2; ++attempt) {
        errno = 0;
        result = ReadHeader(read, net_driver);
        if (!result.ArrayPtr) {
            stats.error = errno ? errno : EINVAL;
            break;
        }
        const size_t bytes = static_cast<size_t>(result.Count) * result.EntryStride;
        entries.resize(bytes);
        errno = 0;
        bool complete = read(result.ArrayPtr, entries.data(), bytes);
        int read_error = complete ? 0 : (errno ? errno : EIO);
        const size_t first_chunk = BaseRW::kPageSize - result.ArrayPtr % BaseRW::kPageSize;
        if (!complete && bytes > first_chunk) {
            stats.paged = true;
            complete = true;
            // Overwrite the entire payload, including any partially copied bulk
            // request. No partial-page success or zero-fill may reach discovery.
            for (size_t off = 0; off < bytes;) {
                const size_t chunk = std::min(
                    bytes - off, BaseRW::kPageSize - (result.ArrayPtr + off) % BaseRW::kPageSize);
                errno = 0;
                if (!read(result.ArrayPtr + off, entries.data() + off, chunk)) {
                    complete = false;
                    read_error = errno ? errno : EIO;
                    break;
                }
                off += chunk;
            }
        }
        errno = 0;
        const auto after = ReadHeader(read, net_driver);
        if (after.ArrayPtr == result.ArrayPtr && after.Count == result.Count) {
            if (complete) return true;
            stats.error = read_error;
            break;
        }
        stats.error = EAGAIN;
        // Retry only a changed, valid header, and only once. A persistent
        // unreadable page cannot turn into an unbounded retry loop.
        if (!after.ArrayPtr || attempt != 0) break;
        stats.retried_header = true;
    }
    entries.clear();
    return false;
}

} // namespace codv::actor_array
