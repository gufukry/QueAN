#pragma once

#include "top_pro_coordinates.h"
#include "../memory/base_rw.h"

#include <array>
#include <cstring>
#include <limits>

namespace codv::top_pro {

using coordinate_recovery::acquisition::Address;
using coordinate_recovery::acquisition::MemoryReader;

inline MemoryReader DriverMemoryReader(BaseRW* driver, int pid) {
    return [driver, pid](Address address, void* destination, std::size_t size) {
        // Only publish a fully read request. The paged backend may have filled
        // an earlier page before failing on a later one.
        std::array<unsigned char, kMaximumPoseReadSize> bytes;
        if (!driver || pid <= 0 || driver->GetPid() != pid || !destination ||
            size == 0 || size > bytes.size() ||
            address > std::numeric_limits<uintptr_t>::max() - size ||
            !driver->readv_physx(pid, static_cast<uintptr_t>(address),
                                bytes.data(), size) || driver->GetPid() != pid) {
            return false;
        }
        std::memcpy(destination, bytes.data(), size);
        return true;
    };
}

// RepMovement's scalar publication counter at actor+0xCC. Two identical
// successful reads supply epoch evidence; a read failure never supplies zero.
inline bool ReadStableReplicationTick(const MemoryReader& memory, Address actor,
                                      std::uint32_t& tick) {
    std::uint32_t first = 0, second = 0;
    if (!memory || !coordinate_recovery::acquisition::valid_pointer(actor) ||
        !memory(actor + 0xCC, &first, sizeof(first)) ||
        !memory(actor + 0xCC, &second, sizeof(second)) || first != second) return false;
    tick = second;
    return true;
}

} // namespace codv::top_pro
