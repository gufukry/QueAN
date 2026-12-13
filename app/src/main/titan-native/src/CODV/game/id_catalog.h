#pragma once

#include <cstdint>

namespace codv::id_catalog {

// 统一的武器 / 人物中文显示名入口。未收录时返回 nullptr。
const char* LookupWeaponDisplayName(int id);
const char* LookupHeroDisplayName(int id);
bool IsNeonHeroId(int id);
bool IsJettHeroId(int id);
bool IsYoruHeroId(int id);
bool IsIsoHeroId(int id);

// Map full CODV ids (and already-normalized protocol ids) to radar protocol ids.
uint8_t LookupWeaponProtocolId(int id);
uint8_t LookupHeroProtocolId(int id);

} // namespace codv::id_catalog
