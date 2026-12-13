// Titan Config · JSON 写入小工具
//
// 替代 runtime_config_store.cpp 里成片的手写 `fprintf(f, "%s\"%s\": %s, ..."`。
// 5 个 helper 覆盖 99% 写入场景：Bool / Int / UInt / Float / String / Rgb / 嵌套 Object。
//
// 设计原则：
//   - 每个 helper 调用 = 一行字段，直接看 (key, value) 对，零样板
//   - 行尾自动判断是否带逗号（最后一字段传 false）
//   - 缩进按层级文本传入（最简，避免维护层级状态）
//   - 不引入 STL string 流，全部用 fprintf，性能与原手写一致
//
// 命名空间：titan::codv::JW（json-writer）。
//
// 用法示例（Trigger）：
//   JW::Bool (f, "    ", "enabled",         t.enabled,         true);
//   JW::UInt (f, "    ", "delayMs",         t.trigger_delay_ms, false);
//
// 与旧代码完全等价：旧 `fprintf(f, "%s\"k\": %s,\n", indent, v ? "true" : "false")`
// 输出 `    "k": true,\n`；新 `JW::Bool(f, "    ", "k", v, true)` 输出同样字节。
#pragma once

#include "../state/cheat_state.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace titan::codv::JW {

// ---- 基础标量 ----
inline void Bool(FILE* f, const char* indent, const char* key, bool v, bool comma) {
    std::fprintf(f, "%s\"%s\": %s%s\n", indent, key, v ? "true" : "false", comma ? "," : "");
}

inline void Int(FILE* f, const char* indent, const char* key, int v, bool comma) {
    std::fprintf(f, "%s\"%s\": %d%s\n", indent, key, v, comma ? "," : "");
}

inline void UInt(FILE* f, const char* indent, const char* key, uint32_t v, bool comma) {
    std::fprintf(f, "%s\"%s\": %u%s\n", indent, key, static_cast<unsigned>(v), comma ? "," : "");
}

inline void Float(FILE* f, const char* indent, const char* key, float v, bool comma) {
    std::fprintf(f, "%s\"%s\": %.3f%s\n", indent, key, v, comma ? "," : "");
}

inline void Str(FILE* f, const char* indent, const char* key, const char* v, bool comma) {
    std::fprintf(f, "%s\"%s\": \"", indent, key);
    const char* value = v ? v : "";
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(value); *p; ++p) {
        switch (*p) {
            case '"': std::fputs("\\\"", f); break;
            case '\\': std::fputs("\\\\", f); break;
            case '\b': std::fputs("\\b", f); break;
            case '\f': std::fputs("\\f", f); break;
            case '\n': std::fputs("\\n", f); break;
            case '\r': std::fputs("\\r", f); break;
            case '\t': std::fputs("\\t", f); break;
            default:
                if (*p < 0x20) {
                    std::fprintf(f, "\\u%04x", static_cast<unsigned>(*p));
                } else {
                    std::fputc(*p, f);
                }
                break;
        }
    }
    std::fprintf(f, "\"%s\n", comma ? "," : "");
}

// ---- RGB 三元组（与原 WriteRgbConfig 字节级一致） ----
inline void Rgb(FILE* f, const char* indent, const char* key,
                const std::array<float, 3>& color, bool comma) {
    std::fprintf(f, "%s\"%sR\": %.3f, \"%sG\": %.3f, \"%sB\": %.3f%s\n",
                 indent, key, color[0], key, color[1], key, color[2], comma ? "," : "");
}

// ---- 嵌套对象的开/收 ----
inline void BeginObject(FILE* f, const char* indent, const char* key) {
    std::fprintf(f, "%s\"%s\": {\n", indent, key);
}
inline void EndObject(FILE* f, const char* indent, bool comma) {
    std::fprintf(f, "%s}%s\n", indent, comma ? "," : "");
}

}  // namespace titan::codv::JW
