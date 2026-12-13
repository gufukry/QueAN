#include "ActorArrayResolver.h"

FActorArrayResult GetLevelActors(BaseRW* drv, uintptr_t net_driver)
{
    if (!drv) return {};
    return codv::actor_array::ReadHeader(
        [drv](uintptr_t address, void* out, size_t size) { return drv->readv(address, out, size); },
        net_driver);
}

bool ReadLevelActorEntries(BaseRW* drv, uintptr_t net_driver, FActorArrayResult& result,
                          std::vector<uint8_t>& entries, FActorArrayReadStats& stats) {
    if (!drv) {
        result = {};
        stats = {};
        stats.error = EINVAL;
        entries.clear();
        return false;
    }
    return codv::actor_array::ReadSnapshot(
        [drv](uintptr_t address, void* out, size_t size) { return drv->readv(address, out, size); },
        net_driver, result, entries, stats);
}
