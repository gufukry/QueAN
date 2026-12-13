#pragma once

#include "../memory/base_rw.h"
#include "ue4/UE4SDK.h"

#include <cstdint>
#include <string>

namespace GameState {

uint64_t NowMs();

inline bool IsValidPtr(uintptr_t p) { return UE4::Offsets::Address::IsValid(p); }

void Update(BaseRW* driver);
bool IsReady();
void Reset();

std::string GetCurrentMapName();
uint32_t GetCurrentMapKey();
uint32_t GetRawMapKey();
uint32_t GetCurrentMapNameVersion();

int GetPid();
uintptr_t GetLibUE4();
uintptr_t GetWorld();
bool IncrementFail();

} // namespace GameState
