#pragma once

#include <initializer_list>
#include <string>

namespace titan::codv {

// titan_config.json 的 schema 版本。**只针对这一个文件**——CFG.json / prefs.json /
// helper.json / loader_identity.json 各自有独立的 schemaVersion,别跟着一起改。
//   1 = aimTrigger 落盘的是 Titan 自造编号(Force/FireOnly/ScopeOnly/ScopeOrFire/
//       ScopeAndFire/CrouchOnly)
//   2 = aimTrigger 落盘的是 ZEN 原生 LockMode 编号(见 cheat_state.h EAimTriggerMode)
//   3 = 各枪组做过一次"开镜自瞄 → 开火自瞄"归一(狙击枪除外);归一只跑这一次,
//       之后用户自己选的开镜会被原样保留。入口 = runtime_config.cpp
//       NormalizeAimTriggerToFire。
// 缺省(键不存在)一律按 1 处理:老文件本来就没写过高于 1 的值。
inline constexpr int kTitanConfigSchemaVersion = 4;
// aimTrigger **编号语义**的分界线:只有低于它的文件才需要换编号
// (runtime_config.cpp 的 MigrateLegacyAimTrigger)。它跟上面的版本号是两件事——
// 版本号会因为别的一次性归一继续往上走,编号语义没变就不能跟着抬,
// 否则 v2 文件会被当成旧编号再迁一次(强锁→开火自瞄)。
inline constexpr int kTitanConfigAimTriggerSchema = 2;
// "开镜→开火"一次性归一的分界线。
inline constexpr int kTitanConfigAimFireDefaultSchema = 3;
// Version 4 makes immediate strong lock the default and migrates old factory
// FireOnly/ScopeOnly values once.
inline constexpr int kTitanConfigAimForceDefaultSchema = 4;

bool LoadTextFile(const char* path, std::string& out);
// Fast structural validation used before applying a config snapshot. It
// rejects truncated roots and unterminated strings without pretending to be a
// full schema validator.
bool IsCompleteJsonObject(const std::string& json);
bool EnsureParentDirectoryExists(const char* path);
bool ReadBoolConfig(const std::string& json, const char* dotted_key, bool fallback);
int ReadIntConfig(const std::string& json, const char* dotted_key, int fallback);
float ReadFloatConfig(const std::string& json, const char* dotted_key, float fallback);
std::string ReadStringConfig(const std::string& json, const char* dotted_key, const char* fallback);

// *Opt 系列：探测式读取。键存在并能解析时填 out 并返回 true，否则返回 false 不动 out。
// 用于 *Any 函数内部 short-circuit：找到第一个有效键就立即返回，不再扫描后续 key
// （旧 *Any 实现永远扫描所有 N 个 key → 配置加载阶段 IO 开销 O(N·json_size)）。
bool ReadBoolConfigOpt  (const std::string& json, const char* dotted_key, bool& out);
bool ReadIntConfigOpt   (const std::string& json, const char* dotted_key, int& out);
bool ReadFloatConfigOpt (const std::string& json, const char* dotted_key, float& out);
bool ReadStringConfigOpt(const std::string& json, const char* dotted_key, std::string& out);

bool ReadBoolConfigAny(const std::string& json, std::initializer_list<std::string> keys, bool fallback);
int ReadIntConfigAny(const std::string& json, std::initializer_list<std::string> keys, int fallback);
float ReadFloatConfigAny(const std::string& json, std::initializer_list<std::string> keys, float fallback);
std::string ReadStringConfigAny(const std::string& json,
                                std::initializer_list<std::string> keys,
                                const char* fallback);
int ReadClampedIntConfigAny(const std::string& json,
                            std::initializer_list<std::string> keys,
                            int fallback,
                            int lo,
                            int hi);
float ReadClampedFloatConfigAny(const std::string& json,
                                std::initializer_list<std::string> keys,
                                float fallback,
                                float lo,
                                float hi);

} // namespace titan::codv
