#include "ue4/FNamePool.h"
#include "ue4/UE4Offsets.h"
#include "../../runtime/driver_diagnostics.h"
#include <vector>

namespace {
template <typename MapT>
void ReleaseMap(MapT& map)
{
    MapT empty;
    map.swap(empty);
}

bool IsReadableUserPtr(uintptr_t ptr)
{
    return UE4::Offsets::Address::IsValid(ptr);
}

void AppendUtf8(std::string& out, uint32_t code_point)
{
    if (code_point <= 0x7F) {
        out.push_back(static_cast<char>(code_point));
    } else if (code_point <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (code_point >> 6)));
        out.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    } else if (code_point <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (code_point >> 12)));
        out.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (code_point >> 18)));
        out.push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    }
}

std::string Utf16ToUtf8(const std::vector<uint16_t>& input)
{
    std::string out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        uint32_t code_point = input[i];
        if (code_point >= 0xD800 && code_point <= 0xDBFF) {
            if (i + 1 < input.size() && input[i + 1] >= 0xDC00 && input[i + 1] <= 0xDFFF) {
                code_point = 0x10000 + ((code_point - 0xD800) << 10) + (input[++i] - 0xDC00);
            } else {
                code_point = 0xFFFD;
            }
        } else if (code_point >= 0xDC00 && code_point <= 0xDFFF) {
            code_point = 0xFFFD;
        }
        AppendUtf8(out, code_point);
    }
    return out;
}
} // namespace

void FNamePool::initialize(uintptr_t gname_ptr) {
    std::lock_guard<std::mutex> guard(s_mutex);
    if (s_gname_ptr == gname_ptr) return;
    s_gname_ptr = gname_ptr;
    ReleaseMap(s_cache);
}

void FNamePool::clear_cache() {
    std::lock_guard<std::mutex> guard(s_mutex);
    ReleaseMap(s_cache);
}

std::string FNamePool::get_name(BaseRW* drv, uint32_t name_index) {
    if (drv == nullptr) return "";
    if (name_index == 0) return "None";

    // 临界区从"整个函数"缩到"查表"和"写表"两小段。中间那段是 4~5 次跨进程 ioctl
    // (chunk / xor key / header / 字符串体), 每次都要陪驱动走一趟内核 —— 原来这
    // 全程都攥着 s_mutex, 于是 reader 线程解一个没缓存的 FName 时, 其他所有线程
    // 连"查一下缓存命中没有"都得排队等它读完。名字解析在角色/道具发现阶段是成批
    // 发生的, 这就是发现拍上的一段串行墙。
    uintptr_t gname = 0;
    {
        std::lock_guard<std::mutex> guard(s_mutex);
        auto it = s_cache.find(name_index);
        if (it != s_cache.end()) return it->second;
        gname = s_gname_ptr;
    }
    // Failure-only diagnostics: normal launches do not log, and enabled launches
    // emit at most one failure per thread every five seconds. Keep the exact
    // pointer/header boundary so a valid World is not mistaken for valid GNames.
    uintptr_t chunk = 0;
    uintptr_t fname_entry = 0;
    uint16_t header = 0;
    auto fail = [&](const char* stage, const char* value = "") -> std::string {
        static thread_local titan::codv::DriverDiagnosticLimiter limiter;
        if (limiter.Due()) {
            std::fprintf(stderr,
                "[WBC-DIAG] fname failure=%s index=%u root=%lx chunk=%lx entry=%lx header=%04x\n",
                stage, name_index, static_cast<unsigned long>(gname),
                static_cast<unsigned long>(chunk), static_cast<unsigned long>(fname_entry),
                static_cast<unsigned>(header));
        }
        return value;
    };
    if (!IsReadableUserPtr(gname)) return fail("root");

    // ZEN sub_410497838 @0x410497914 rejects index > 0x2000FFFF (not a >>29 test).
    if (name_index > 0x2000FFFFu) return fail("index");

    uintptr_t fname_pool = gname + UE4::Offsets::FNamePoolLayout::Pool;
    uint32_t block_index = name_index >> 16;
    uint32_t block = UE4::Offsets::FNamePoolLayout::BlockStride * block_index;
    uint32_t offset = (2 * name_index) & UE4::Offsets::FNamePoolLayout::EntryOffsetMask;

    if (!drv->readv(fname_pool + block, &chunk, sizeof(chunk))) {
        return fail("chunk_read");
    }
    if (block == 0) {
        uint64_t xor_key = 0;
        if (!drv->readv(gname + UE4::Offsets::FNamePoolLayout::XorKey,
                        &xor_key, sizeof(xor_key))) {
            return fail("xor_key_read");
        }
        chunk ^= xor_key;
    }
    if (!IsReadableUserPtr(chunk)) {
        return fail("chunk");
    }

    fname_entry = chunk + offset;
    if (!IsReadableUserPtr(fname_entry)) return fail("entry");

    if (!drv->readv(fname_entry, &header, sizeof(header))) {
        return fail("header_read");
    }
    uintptr_t str_addr = static_cast<uintptr_t>(fname_entry) + UE4::Offsets::FNamePoolLayout::HeaderSize;
    if (!IsReadableUserPtr(str_addr)) return fail("string_address");
    size_t str_len = (header >> 6);
    bool is_wide = (header & 1) != 0;

    // ZEN sub_410497838 @0x410497a14 accepts length in [1,249] ((len-1) < 0xF9).
    if (str_len == 0 || str_len > 249) return fail("header", "None");

    std::string result;
    if (is_wide) {
        std::vector<uint16_t> utf16(str_len);
        if (!drv->readv(str_addr, utf16.data(), utf16.size() * sizeof(uint16_t))) {
            return fail("wide_read");
        }
        result = Utf16ToUtf8(utf16);
    } else {
        result.resize(str_len);
        if (!drv->readv(str_addr, result.data(), result.size())) {
            return fail("ansi_read");
        }
    }

    // 临时 readv 失败、空条目或无效首字符都不做负缓存，下一帧允许重试。
    if (result.empty() || result.front() == '\0') {
        return fail("empty_text");
    }
    // 容量到顶整表清空。原先是 erase(begin()) —— unordered_map 的 begin() 是
    // 桶序不是插入序，既不是 LRU 也不是 FIFO，只是随机丢一条，然后下一次插入又
    // 立刻满、再随机丢一条，稳态退化成"每次插入都驱逐"。ZEN 同一 idiom 是整表
    // 清空(s_boneSmooth 超 128 条 delete 全表)，摊销到每 kCacheMax 次一次。
    std::lock_guard<std::mutex> guard(s_mutex);
    // 锁放开的这段时间里可能有人 initialize() 换了 gname 并清了表。那这条是按旧
    // 池子解出来的, 不能写进新表 —— 直接返回给本次调用方 (旧写法里 initialize
    // 会等这次读完再清表, 净效果同样是"这条不留在表里")。
    if (s_gname_ptr != gname) {
        return result;
    }
    if (s_cache.size() >= kCacheMax) {
        ReleaseMap(s_cache);
    }
    s_cache[name_index] = result;
    return result;
}
