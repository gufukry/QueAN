#pragma once

#include "actor_array_snapshot.h"

#include <cstdint>
#include <cstddef>

// 当前版本只使用 UNetDriver.Actors：数组条目 stride 0x10，
// 每个条目保存一个间接对象指针，真实 actor 位于该对象 +0x48。
// 入参是 UWorld::NetDriver 解析后的指针，不是 world 本身 —— world+NetDriver
// 由 UpdateFrame 每帧解析一次后同时喂给 self 链和这里，避免同帧读两遍。
FActorArrayResult GetLevelActors(BaseRW* drv, uintptr_t net_driver);
bool ReadLevelActorEntries(BaseRW* drv, uintptr_t net_driver, FActorArrayResult& result,
                          std::vector<uint8_t>& entries, FActorArrayReadStats& stats);
