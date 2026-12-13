#include "ue4/FNamePool.h"
#include "ue4/UE4Offsets.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include <cerrno>
namespace {
std::unordered_map<uintptr_t, unsigned char> memory;
uintptr_t fail_at = 0;
void put(uintptr_t address, const void* value, size_t size) {
    const auto* bytes = static_cast<const unsigned char*>(value);
    for (size_t i=0; i<size; ++i) memory[address+i] = bytes[i];
}
template<class T> void put(uintptr_t address, T value) { put(address, &value, sizeof(value)); }
constexpr uintptr_t root = 0x100000, chunk = 0x300000;
constexpr uint32_t kNameIndex = 0x10010;
constexpr uintptr_t entry = chunk + 0x20;
void reset() { memory.clear(); fail_at=0; FNamePool::initialize(0); FNamePool::initialize(root); }
void ansi(const char* value) {
    put(root + UE4::Offsets::FNamePoolLayout::Pool + 8, chunk);
    put<uint16_t>(entry, uint16_t(std::strlen(value) << 6));
    put(entry+2,value,std::strlen(value));
}
}
struct BaseRW::Impl {};
BaseRW::BaseRW() = default;
BaseRW::~BaseRW() = default;
bool BaseRW::readv(uintptr_t address, void* out, size_t size) {
    if(address == fail_at) { errno=EFAULT; return false; }
    for(size_t i=0;i<size;++i) if(memory.count(address+i)==0) { errno=EFAULT; return false; }
    auto* bytes=static_cast<unsigned char*>(out);
    for(size_t i=0;i<size;++i) bytes[i]=memory.at(address+i);
    return true;
}
int main() {
    BaseRW drv;
    reset(); ansi("BP_TrainingRobot_C");
    assert(FNamePool::get_name(&drv,kNameIndex)=="BP_TrainingRobot_C");
    memory.clear(); assert(FNamePool::get_name(&drv,kNameIndex)=="BP_TrainingRobot_C"); // positive cache
    FNamePool::clear_cache(); assert(FNamePool::get_name(&drv,kNameIndex).empty());
    ansi("BP_PlayerCharacter_C"); assert(FNamePool::get_name(&drv,kNameIndex)=="BP_PlayerCharacter_C");
    for (uintptr_t stage : {root+0x48, entry, entry+2}) {
        reset(); ansi("BP_PlayerCharacter_C"); fail_at=stage;
        assert(FNamePool::get_name(&drv,kNameIndex).empty());
        fail_at=0; assert(FNamePool::get_name(&drv,kNameIndex)=="BP_PlayerCharacter_C"); // no failure caching
    }
    reset(); ansi("BP_PlayerCharacter_C"); put<uint16_t>(entry,0);
    assert(FNamePool::get_name(&drv,kNameIndex)=="None");
    ansi("BP_PlayerCharacter_C"); assert(FNamePool::get_name(&drv,kNameIndex)=="BP_PlayerCharacter_C");
    reset(); ansi("BP_PlayerCharacter_C"); put<unsigned char>(entry+2,0);
    assert(FNamePool::get_name(&drv,kNameIndex).empty());
    ansi("BP_PlayerCharacter_C"); assert(FNamePool::get_name(&drv,kNameIndex)=="BP_PlayerCharacter_C");
    reset(); const uintptr_t key=0x198274651982ULL;
    put(root+0x40,chunk^key); put(root+0x10040,key);
    put<uint16_t>(entry,5<<6); put(entry+2,"Spine",5);
    fail_at=root+0x10040; assert(FNamePool::get_name(&drv,0x10).empty());
    fail_at=0; assert(FNamePool::get_name(&drv,0x10)=="Spine");
    reset(); ansi("abc"); const uint16_t text[]={0x0041,0x4e2d,0xd83d,0xde00};
    put<uint16_t>(entry,(4<<6)|1); put(entry+2,text,sizeof(text));
    assert(FNamePool::get_name(&drv,kNameIndex)=="A\xe4\xb8\xad\xf0\x9f\x98\x80");
    FNamePool::initialize(root+0x80000); assert(FNamePool::get_name(&drv,kNameIndex).empty());
    assert(FNamePool::get_name(&drv,0)=="None");
    assert(FNamePool::get_name(&drv,0x20010000).empty());
    assert(FNamePool::get_name(nullptr,kNameIndex).empty());
    std::puts("FNamePool production tests passed: cache, retry, header, XOR, UTF-16, pool change, bounds");
}

