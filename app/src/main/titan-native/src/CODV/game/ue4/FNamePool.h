#pragma once

#include "../memory/base_rw.h"

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

class FNamePool {
public:
    static void initialize(uintptr_t gname_ptr);
    static std::string get_name(BaseRW* drv, uint32_t name_index);
    static void clear_cache();

private:
    static inline uintptr_t s_gname_ptr = 0;
    static inline std::mutex s_mutex;
    static inline std::unordered_map<uint32_t, std::string> s_cache;
    static constexpr size_t kCacheMax = 512;
};
