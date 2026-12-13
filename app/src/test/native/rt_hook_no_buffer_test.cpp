// Host-only contract test. All requests use FakeIoctl; no driver is loaded.
#include "rt_hook_no_buffer.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace titan::driver::rt_no_buffer;
namespace {
int calls = 0, last_pid = 0, read_calls = 0, base_calls = 0, gyro_calls = 0;
unsigned long last_op = 0;
bool fail = false, perform_copy = true, gyro_rejected = false;
bool base_found = true, maps_available = false;
int fail_read_at = -1;  // 0-based index among kRead calls
int last_gyro_enable = -1;
std::string maps_text;
char last_name[256];

int FakePid() { return 1234; }
bool FakeMaps(int, std::string* out) {
    if (!maps_available) return false;
    *out = maps_text;
    return true;
}
int FakeIoctl(int fd, unsigned long op, void* arg) {
    assert(fd == 0);
    ++calls; last_op = op;
    if (fail) { errno = ENOTTY; return -1; }
    if (op == kRead || op == kWrite) {
        auto& cmd = *static_cast<CopyMemory*>(arg);
        last_pid = cmd.pid;
        if (op == kRead) {
            const int index = read_calls++;
            if (index == fail_read_at) { errno = EFAULT; return -1; }
            // The module stops at the page end and still reports success, so a
            // request that crosses a page would silently lose its tail.
            const size_t room = kPageSize - (cmd.address & (kPageSize - 1));
            assert(cmd.size <= room && "client issued a cross-page read");
            if (perform_copy) std::memcpy(cmd.buffer, reinterpret_cast<void*>(cmd.address), cmd.size);
        } else if (perform_copy) {
            std::memcpy(reinterpret_cast<void*>(cmd.address), cmd.buffer, cmd.size);
        }
    } else if (op == kModuleBase) {
        auto& cmd = *static_cast<ModuleBase*>(arg);
        ++base_calls;
        const size_t length = std::strlen(cmd.name);
        for (size_t i = length; i < 255; ++i) assert(cmd.name[i] == 0);
        std::memcpy(last_name, cmd.name, 256);
        last_pid = cmd.pid;
        cmd.base = base_found ? 0x12345000 : 0;
    } else if (op == kGyro) {
        auto& cmd = *static_cast<GyroCommand*>(arg);
        assert(cmd.type_mask == 3);
        ++gyro_calls;
        last_gyro_enable = cmd.enable;
        if (gyro_rejected) cmd.enable = 0;
    } else {
        assert(false && "unexpected protocol command");
    }
    return 0;
}

alignas(kPageSize) unsigned char region[3 * kPageSize];

void TestPageSplit() {
    Client client(FakeIoctl, FakePid, FakeMaps);
    assert(client.connect());
    for (size_t i = 0; i < sizeof(region); ++i) region[i] = static_cast<unsigned char>(i * 131 + 7);
    static unsigned char out[sizeof(region)];
    const struct { size_t offset, size; int expected_calls; } cases[] = {
        {0, 1, 1},
        {0, kPageSize, 1},
        {kPageSize, kPageSize, 1},
        {kPageSize - 1, 1, 1},
        {kPageSize - 1, 2, 2},
        {kPageSize - 8, 8, 1},
        {kPageSize - 8, 9, 2},
        {4000, 6000, 3},
        {1, 3 * kPageSize - 1, 3},
        {kPageSize + 17, kPageSize, 2},
    };
    for (const auto& c : cases) {
        std::memset(out, 0xAA, sizeof(out));
        read_calls = 0;
        assert(client.read(77, reinterpret_cast<uintptr_t>(region + c.offset), out, c.size));
        assert(read_calls == c.expected_calls);
        assert(std::memcmp(out, region + c.offset, c.size) == 0);
        assert(out[c.size] == 0xAA);  // nothing written past the request
    }

    // A failing chunk fails the read and leaves no stale or partial-garbage tail.
    std::memset(out, 0xAA, sizeof(out));
    read_calls = 0;
    fail_read_at = 1;
    assert(!client.read(77, reinterpret_cast<uintptr_t>(region + 4000), out, 6000));
    fail_read_at = -1;
    assert(std::memcmp(out, region + 4000, 96) == 0);
    for (size_t i = 96; i < 6000; ++i) assert(out[i] == 0);
    assert(out[6000] == 0xAA);

    // Writes are one request: the module walks the pages itself.
    unsigned char payload[6000];
    std::memset(payload, 0x5C, sizeof(payload));
    const int before = calls;
    assert(client.write(88, reinterpret_cast<uintptr_t>(region + 4000), payload, sizeof(payload)));
    assert(calls == before + 1 && last_op == kWrite && region[4000] == 0x5C && region[9999] == 0x5C);
}

constexpr char kMaps[] =
    "6fff000000-6fff001000 rw-p 00000000 00:00 0                              [anon:libUE4.so]\n"
    "7000000000-7000001000 r--p 00000000 fd:05 123   /data/app/~~x/com.pkg/lib/arm64/libUE4.so\n"
    "7000001000-7000200000 r-xp 00001000 fd:05 123   /data/app/~~x/com.pkg/lib/arm64/libUE4.so\n"
    "7100000000-7100001000 r--p 00000000 fd:05 99    /system/lib64/libUE4.so.bak\n"
    "7200000000-7200001000 r--p 00000000 fd:05 98    /data/app/my app/lib foo.so\r\n"
    "7300000000-7300001000 r--p 00000000 fd:05 97    /data/app/xlibUE4.so\n"
    "7400000000-7400001000 r--p 00000000 fd:05 96    /data/app/libgone.so (deleted)\n"
    "7500000000-7500001000 rw-p 00000000 00:00 0\n"
    "garbage line\n";

void TestMapsParser() {
    const std::string maps = kMaps;
    const auto find = [&](const char* name) { return ModuleBaseFromMaps(maps, name, std::strlen(name)); };
    assert(find("libUE4.so") == 0x7000000000ull);   // first mapping, exact basename
    assert(find("libUE4.so.bak") == 0x7100000000ull);
    assert(find("lib foo.so") == 0x7200000000ull);  // spaces and CRLF
    assert(find("xlibUE4.so") == 0x7300000000ull);
    assert(find("libgone.so") == 0);                // "(deleted)" is part of the basename
    assert(find("UE4.so") == 0 && find("libUE4") == 0 && find("libUE4.so.") == 0);
    assert(find("[anon:libUE4.so]") == 0);          // not file-backed
    assert(ModuleBaseFromMaps("", "libUE4.so", 9) == 0);
}

void TestModuleBase() {
    Client client(FakeIoctl, FakePid, FakeMaps);
    base_calls = 0;
    assert(client.module_base(10, "libUE4.so") == 0);  // not connected: no request
    assert(base_calls == 0);
    assert(client.connect());

    maps_available = true;
    maps_text = kMaps;
    base_found = true;
    base_calls = 0;
    assert(client.module_base(10, "libUE4.so") == 0x12345000);
    assert(base_calls == 1 && last_pid == 10 && std::strcmp(last_name, "libUE4.so") == 0);
    assert(client.module_base(10, "libUE4.so") == 0x12345000);  // cached, no request
    assert(base_calls == 1);

    // The module is asked once per target. Later lookups use the maps file.
    base_found = false;
    assert(client.module_base(11, "libUE4.so") == 0x7000000000ull);
    assert(base_calls == 2);
    assert(client.module_base(11, "lib foo.so") == 0x7200000000ull);
    assert(client.module_base(11, "libmissing.so") == 0);
    assert(client.module_base(11, "libmissing.so") == 0);
    assert(base_calls == 2);

    // No maps file and not found: report failure, still no extra module request.
    maps_available = false;
    assert(client.module_base(12, "libUE4.so") == 0);
    assert(client.module_base(12, "libUE4.so") == 0);
    assert(base_calls == 3);

    // Back to the earlier target: its cache was dropped when the target changed.
    maps_available = true;
    base_found = true;
    assert(client.module_base(10, "libUE4.so") == 0x12345000);
    assert(base_calls == 4);

    client.disconnect();
    assert(client.module_base(10, "libUE4.so") == 0 && base_calls == 4);
    assert(client.connect());
    assert(client.module_base(10, "libUE4.so") == 0x12345000 && base_calls == 5);
    maps_available = false;
}

void TestEmergencyDisable() {
    Client client(FakeIoctl, FakePid, FakeMaps);
    assert(client.connect());
    assert(client.gyro(1.0f, 2.0f, 0.0f, true));
    gyro_calls = 0;
    client.emergency_gyro_disable();
    assert(gyro_calls == 2 && last_gyro_enable == 0);
    assert(!client.gyro(1.0f, 2.0f, 0.0f, true));  // no new injection after a termination request
    assert(gyro_calls == 2);
    assert(client.gyro(0.0f, 0.0f, 0.0f, false));  // disabling stays allowed
    assert(gyro_calls == 3 && last_gyro_enable == 0);
}
}

int main() {
    Client client(FakeIoctl, FakePid, FakeMaps);
    uint64_t original = 0x1234567812345678ULL, copied = 0;
    assert(!client.read(1, reinterpret_cast<uintptr_t>(&original), &copied, 8));
    assert(calls == 0);
    perform_copy = false;
    assert(!client.connect()); // rc==0 alone is not a successful probe
    perform_copy = true; fail = true;
    assert(!client.connect()); // ENOTTY must not be accepted
    fail = false;
    assert(client.connect());
    assert(last_pid == FakePid() && last_op == kRead);
    const int after_connect = calls;
    assert(client.connect() && calls == after_connect);
    assert(client.read(77, reinterpret_cast<uintptr_t>(&original), &copied, 8));
    assert(last_pid == 77 && copied == original);
    uint64_t value = 42;
    assert(client.write(88, reinterpret_cast<uintptr_t>(&original), &value, 8));
    assert(last_pid == 88 && original == 42 && last_op == kWrite);
    original = 0x1234567812345678ULL;
    assert(client.module_base(99, "libtest.so") == 0x12345000);
    assert(last_pid == 99 && last_op == kModuleBase && std::strcmp(last_name, "libtest.so") == 0);
    assert(client.gyro(1.0f, 2.0f, 0.0f, true));
    assert(client.gyro(0.0f, 0.0f, 0.0f, false));
    gyro_rejected = true;
    assert(!client.gyro(1.0f, 2.0f, 0.0f, true));
    gyro_rejected = false;
    const int valid_calls = calls;
    assert(!client.read(0, reinterpret_cast<uintptr_t>(&original), &copied, 8));
    assert(!client.read(1, 0, &copied, 8));
    assert(!client.read(1, reinterpret_cast<uintptr_t>(&original), nullptr, 8));
    assert(!client.read(1, reinterpret_cast<uintptr_t>(&original), &copied, 0));
    assert(!client.read(1, UINTPTR_MAX - 3, &copied, 8));
    assert(!client.write(1, UINTPTR_MAX - 3, &value, 8));
    assert(!client.gyro(std::numeric_limits<float>::quiet_NaN(), 0, 0, true));
    assert(client.module_base(1, "") == 0);
    char too_long[257]; std::memset(too_long, 'x', 256); too_long[256] = 0;
    assert(client.module_base(1, too_long) == 0);
    assert(calls == valid_calls);
    fail = true;
    assert(!client.read(77, reinterpret_cast<uintptr_t>(&original), &copied, 8));
    assert(copied == 0);  // a failed read never leaves stale data behind
    assert(!client.write(77, reinterpret_cast<uintptr_t>(&original), &value, 8));
    assert(client.module_base(77, "libtest.so") == 0);
    assert(!client.gyro(0, 0, 0, false));
    client.disconnect();
    assert(!client.connected());
    const int stopped_calls = calls;
    assert(!client.read(77, reinterpret_cast<uintptr_t>(&original), &copied, 8));
    assert(calls == stopped_calls);
    fail = false;
    assert(client.connect());

    TestPageSplit();
    TestMapsParser();
    TestModuleBase();
    TestEmergencyDisable();
    std::puts("PASS: independent ABI, self-probe, PID, page-split reads, read/write, base once-per-target + maps, padding, gyro reply, emergency disable, failure gates, disconnect/reconnect");
}
