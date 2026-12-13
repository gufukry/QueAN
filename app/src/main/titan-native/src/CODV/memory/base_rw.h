#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

// CODV has one memory backend surface. Driver selection stays inside this class;
// callers do not need an abstract BaseRW plus a second adapter implementation.
class BaseRW final {
public:
    BaseRW();
    ~BaseRW();

    BaseRW(const BaseRW&) = delete;
    BaseRW& operator=(const BaseRW&) = delete;

    bool readv(uintptr_t address, void* buffer, size_t size);
    bool writev(uintptr_t address, void* buffer, size_t size);
    uintptr_t get_module_base(const char* name);

    // 单一分页粒度。PhysX/Embree 会读很长的区间，而部分后端拒绝跨页请求，
    // 一次跨页请求失败会连累整段 —— 所以按 4 KB 切。ZEN 的扫描块大小同为
    // 0x1000（qword_410DA3860）。**这是全项目唯一的分页常量**，
    // PhysxBridge 的批量合并直接复用它，别再定义第二个。
    static constexpr size_t kPageSize = 4096;

    // pid 校验 + 按 kPageSize 切分后逐段 readv。调用方若已自行保证请求不跨页
    // （如 PhysxBridge 的页分组），直接用 readv，别经这里二次切分。
    bool readv_physx(int pid, uintptr_t address, void* buffer, size_t size);
    // PID 获取的唯一入口。内核驱动走它的查询接口，
    // 失败再退回 /proc 扫描。
    // 调用方只有 GameState::ResolveProcess 一处 ——
    // 它负责 GetProcessStartTime 会话校验，别在别处再造第二条解析路径。
    int find_process(const char* package_name);
    static bool IsProcessCmdline(int pid, const char* package_name);
    static uint64_t GetProcessStartTime(int pid);

    int GetPid() const {
        return static_cast<int>(static_cast<uint32_t>(
            s_target_state.load(std::memory_order_acquire)));
    }
    void set_pid(int pid);
    static int get_global_pid() {
        return static_cast<int>(static_cast<uint32_t>(
            s_target_state.load(std::memory_order_acquire)));
    }
    static void set_global_pid(int pid);

    template <typename T>
    T read(uintptr_t address) {
        T value{};
        readv(address, &value, sizeof(value));
        return value;
    }

    template <typename T>
    bool write(uintptr_t address, T value) {
        return writev(address, &value, sizeof(value));
    }

private:
    struct Impl;

    // High 32 bits are the target generation, low 32 bits are the PID. Keeping
    // them in one atomic prevents readers from observing a PID/generation pair
    // from different process sessions.
    static std::atomic<uint64_t> s_target_state;
    std::unique_ptr<Impl> impl_;
};
