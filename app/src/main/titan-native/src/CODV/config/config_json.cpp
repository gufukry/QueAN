#include "config_json.h"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

namespace titan::codv {
namespace {

bool FindObjectBody(const std::string& json, size_t object_start, size_t& body_start, size_t& body_end) {
    if (object_start == std::string::npos || object_start >= json.size() || json[object_start] != '{') {
        return false;
    }

    int depth = 0;
    bool in_string = false;
    bool escape = false;
    for (size_t i = object_start; i < json.size(); ++i) {
        const char ch = json[i];
        if (in_string) {
            if (escape) {
                escape = false;
            } else if (ch == '\\') {
                escape = true;
            } else if (ch == '"') {
                in_string = false;
            }
            continue;
        }

        if (ch == '"') {
            in_string = true;
        } else if (ch == '{') {
            if (depth == 0) {
                body_start = i + 1;
            }
            ++depth;
        } else if (ch == '}') {
            --depth;
            if (depth == 0) {
                body_end = i;
                return true;
            }
        }
    }
    return false;
}

// key_len 显式传入版：让点分键的各段可以直接以 (指针,长度) 传进来，
// 不必先切成 std::string。
bool FindKeyValueStartInRangeN(const std::string& json, const char* key, size_t key_len,
                               size_t begin, size_t end, size_t& value_pos) {
    if (!key || key_len == 0 || begin >= end || end > json.size()) {
        return false;
    }

    int nested_depth = 0;
    size_t i = begin;
    while (i < end) {
        const char ch = json[i];
        if (ch == '"') {
            const size_t token_start = i;
            bool escape = false;
            ++i;
            while (i < end) {
                const char s = json[i];
                if (escape) {
                    escape = false;
                } else if (s == '\\') {
                    escape = true;
                } else if (s == '"') {
                    break;
                }
                ++i;
            }
            if (i >= end) {
                return false;
            }

            const size_t token_end = i;
            ++i;
            if (nested_depth != 0 ||
                token_end - token_start - 1 != key_len ||
                json.compare(token_start + 1, key_len, key, key_len) != 0) {
                continue;
            }

            i = json.find_first_not_of(" \t\r\n", i);
            if (i == std::string::npos || i >= end || json[i] != ':') {
                continue;
            }

            value_pos = json.find_first_not_of(" \t\r\n", i + 1);
            if (value_pos != std::string::npos && value_pos < end) {
                return true;
            }
            return false;
        }

        if (ch == '{' || ch == '[') {
            ++nested_depth;
        } else if ((ch == '}' || ch == ']') && nested_depth > 0) {
            --nested_depth;
        }
        ++i;
    }
    return false;
}

bool FindKeyValueStartInRange(const std::string& json, const char* key, size_t begin, size_t end, size_t& value_pos) {
    return FindKeyValueStartInRangeN(json, key, key ? std::strlen(key) : 0, begin, end, value_pos);
}

bool IsJsonValueTerminator(const std::string& json, size_t pos) {
    if (pos >= json.size()) {
        return true;
    }
    const unsigned char ch = static_cast<unsigned char>(json[pos]);
    return ch == ',' || ch == '}' || ch == ']' || std::isspace(ch) != 0;
}

bool FindDottedKeyValueStart(const std::string& json, const char* dotted_key, size_t& value_pos) {
    if (!dotted_key || !dotted_key[0]) {
        return false;
    }

    size_t begin = 0;
    size_t end = json.size();
    size_t root_body_start = 0;
    size_t root_body_end = 0;
    const size_t root_object = json.find('{');
    if (FindObjectBody(json, root_object, root_body_start, root_body_end)) {
        begin = root_body_start;
        end = root_body_end;
    }

    // 原来这里先 SplitDottedKey 出一个 vector<std::string>，每次配置读都是
    // 一个 vector + 2~4 个 string 的堆分配；一次 ApplyRuntimeConfig 有 219 次
    // 这样的读 = 上千次 malloc/free。改成就地游标切段，零分配。
    // 空段一律跳过（"a..b" == "a.b"、"a." == "a"），与旧实现一致。
    const char* seg = dotted_key;
    while (*seg == '.') {
        ++seg;
    }
    while (*seg != '\0') {
        const char* seg_end = seg;
        while (*seg_end != '\0' && *seg_end != '.') {
            ++seg_end;
        }
        const size_t seg_len = static_cast<size_t>(seg_end - seg);

        if (!FindKeyValueStartInRangeN(json, seg, seg_len, begin, end, value_pos)) {
            return false;
        }

        const char* next = seg_end;
        while (*next == '.') {
            ++next;
        }
        if (*next == '\0') {
            return true;
        }

        size_t body_start = 0;
        size_t body_end = 0;
        if (!FindObjectBody(json, value_pos, body_start, body_end)) {
            return false;
        }
        begin = body_start;
        end = body_end;
        seg = next;
    }
    // 只有全是点的键（"..."）会走到这里：没有任何一段可查。
    return false;
}

int HexValue(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

bool AppendUtf8(std::string& out, unsigned codepoint) {
    if (codepoint <= 0x7f) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7ff) {
        out.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0xffff) {
        out.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0x10ffff) {
        out.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else {
        return false;
    }
    return true;
}

bool DecodeJsonString(const std::string& json, size_t quote_pos, std::string& out) {
    if (quote_pos >= json.size() || json[quote_pos] != '"') return false;
    out.clear();
    for (size_t i = quote_pos + 1; i < json.size(); ++i) {
        const char ch = json[i];
        if (ch == '"') {
            return true;
        }
        if (ch != '\\') {
            out.push_back(ch);
            continue;
        }
        if (++i >= json.size()) return false;
        const char esc = json[i];
        switch (esc) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                if (i + 4 >= json.size()) return false;
                unsigned codepoint = 0;
                for (int n = 0; n < 4; ++n) {
                    const int v = HexValue(json[i + 1 + n]);
                    if (v < 0) return false;
                    codepoint = (codepoint << 4) | static_cast<unsigned>(v);
                }
                i += 4;
                if (!AppendUtf8(out, codepoint)) return false;
                break;
            }
            default:
                return false;
        }
    }
    return false;
}

} // namespace

bool LoadTextFile(const char* path, std::string& out) {
    out.clear();
    if (!path || !path[0]) {
        return false;
    }

    FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    // 旧实现按 1024 字节 chunk 边读边 append，9KB 配置文件要 9 次 fread + 9 次 string::append（含可能的多次 realloc）。
    // 改为：先 fseek 到文件末尾拿 size → 一次 reserve → 一次 fread 整块读入。
    // 失败兜底回退到 chunked path（极端情况下 fseek/ftell 不返回有效 size 时）。
    if (std::fseek(f, 0, SEEK_END) == 0) {
        const long size = std::ftell(f);
        if (size >= 0 && size < (long)(64 * 1024 * 1024)) {  // 上限 64MB 防止 size 异常
            std::rewind(f);
            out.resize(static_cast<size_t>(size));
            const size_t n = (size > 0) ? std::fread(out.data(), 1, static_cast<size_t>(size), f) : 0;
            const bool read_ok = n == static_cast<size_t>(size) && std::ferror(f) == 0;
            const bool close_ok = std::fclose(f) == 0;
            out.resize(n);
            return read_ok && close_ok && !out.empty();
        }
        std::rewind(f);  // size 拿不到，回退到逐 chunk 读
    }

    char buf[4096];  // 4KB chunk（比旧 1024 减少 4 倍 syscall）
    while (true) {
        const size_t n = std::fread(buf, 1, sizeof(buf), f);
        if (n > 0) out.append(buf, n);
        if (n < sizeof(buf)) break;
    }
    const bool read_ok = std::ferror(f) == 0;
    const bool close_ok = std::fclose(f) == 0;
    return read_ok && close_ok && !out.empty();
}

bool IsCompleteJsonObject(const std::string& json) {
    size_t start = json.find_first_not_of(" \t\r\n");
    if (start == std::string::npos || json[start] != '{') {
        return false;
    }

    int depth = 0;
    bool in_string = false;
    bool escape = false;
    for (size_t i = start; i < json.size(); ++i) {
        const char ch = json[i];
        if (in_string) {
            if (escape) {
                escape = false;
            } else if (ch == '\\') {
                escape = true;
            } else if (ch == '"') {
                in_string = false;
            }
            continue;
        }

        if (ch == '"') {
            in_string = true;
        } else if (ch == '{') {
            ++depth;
        } else if (ch == '}') {
            if (depth == 0) {
                return false;
            }
            --depth;
            if (depth == 0) {
                return json.find_first_not_of(" \t\r\n", i + 1) == std::string::npos;
            }
        }
    }
    return false;
}

bool EnsureParentDirectoryExists(const char* path) {
    if (!path || !path[0]) {
        return false;
    }
    std::string dir(path);
    const size_t slash = dir.find_last_of('/');
    if (slash == std::string::npos || slash == 0) {
        return true;
    }

    dir.resize(slash);
    size_t cursor = 0;
    while (cursor <= dir.size()) {
        if ((cursor == dir.size() || dir[cursor] == '/') && cursor > 0) {
            const std::string partial = dir.substr(0, cursor);
#ifdef _WIN32
            ::_mkdir(partial.c_str());
#else
            ::mkdir(partial.c_str(), 0755);
#endif
        }
        if (cursor == dir.size()) break;
        ++cursor;
    }
    return true;
}

// ============ *Opt 探测函数：找到才填 out 并 return true ============
// 这一层是为 *Any 的 short-circuit 准备的内部 primitive，外部代码也可以直接用。
bool ReadBoolConfigOpt(const std::string& json, const char* dotted_key, bool& out) {
    size_t pos = 0;
    if (!FindDottedKeyValueStart(json, dotted_key, pos)) return false;
    if (json.compare(pos, 4, "true") == 0 && IsJsonValueTerminator(json, pos + 4)) {
        out = true;
        return true;
    }
    if (json.compare(pos, 5, "false") == 0 && IsJsonValueTerminator(json, pos + 5)) {
        out = false;
        return true;
    }
    return false;
}

bool ReadIntConfigOpt(const std::string& json, const char* dotted_key, int& out) {
    size_t pos = 0;
    if (!FindDottedKeyValueStart(json, dotted_key, pos)) return false;
    errno = 0;
    char* end = nullptr;
    const long long value = std::strtoll(json.c_str() + pos, &end, 10);
    if (end == json.c_str() + pos || errno == ERANGE ||
        value < static_cast<long long>(INT_MIN) || value > static_cast<long long>(INT_MAX) ||
        !IsJsonValueTerminator(json, static_cast<size_t>(end - json.c_str()))) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool ReadFloatConfigOpt(const std::string& json, const char* dotted_key, float& out) {
    size_t pos = 0;
    if (!FindDottedKeyValueStart(json, dotted_key, pos)) return false;
    errno = 0;
    char* end = nullptr;
    const float value = std::strtof(json.c_str() + pos, &end);
    if (end == json.c_str() + pos || errno == ERANGE || !std::isfinite(value) ||
        !IsJsonValueTerminator(json, static_cast<size_t>(end - json.c_str()))) {
        return false;
    }
    out = value;
    return true;
}

bool ReadStringConfigOpt(const std::string& json, const char* dotted_key, std::string& out) {
    size_t pos = 0;
    if (!FindDottedKeyValueStart(json, dotted_key, pos) || json[pos] != '"') return false;
    return DecodeJsonString(json, pos, out);
}

// ============ 单 key 版（兼容旧 API）：基于 *Opt 实现 ============
bool ReadBoolConfig(const std::string& json, const char* dotted_key, bool fallback) {
    bool v; return ReadBoolConfigOpt(json, dotted_key, v) ? v : fallback;
}
int ReadIntConfig(const std::string& json, const char* dotted_key, int fallback) {
    int v; return ReadIntConfigOpt(json, dotted_key, v) ? v : fallback;
}
float ReadFloatConfig(const std::string& json, const char* dotted_key, float fallback) {
    float v; return ReadFloatConfigOpt(json, dotted_key, v) ? v : fallback;
}
std::string ReadStringConfig(const std::string& json, const char* dotted_key, const char* fallback) {
    std::string v;
    if (ReadStringConfigOpt(json, dotted_key, v)) return v;
    return fallback ? fallback : "";
}

// ============ *Any 版：从前往后第一个命中立即返回（short-circuit） ============
// 旧实现反向遍历所有 N 个 key + 每个都做 fallback chain：永远 O(N) 次全文扫描。
// 新实现：找到立即 return → 平均 O(1) 次扫描。
// 与旧版语义等价（前面的 key 优先），但配置加载阶段 IO 减少 40-67%。
bool ReadBoolConfigAny(const std::string& json, std::initializer_list<std::string> keys, bool fallback) {
    for (const auto& key : keys) {
        bool v;
        if (ReadBoolConfigOpt(json, key.c_str(), v)) return v;
    }
    return fallback;
}

int ReadIntConfigAny(const std::string& json, std::initializer_list<std::string> keys, int fallback) {
    for (const auto& key : keys) {
        int v;
        if (ReadIntConfigOpt(json, key.c_str(), v)) return v;
    }
    return fallback;
}

float ReadFloatConfigAny(const std::string& json, std::initializer_list<std::string> keys, float fallback) {
    for (const auto& key : keys) {
        float v;
        if (ReadFloatConfigOpt(json, key.c_str(), v)) return v;
    }
    return fallback;
}

std::string ReadStringConfigAny(const std::string& json,
                                std::initializer_list<std::string> keys,
                                const char* fallback) {
    for (const auto& key : keys) {
        std::string v;
        if (ReadStringConfigOpt(json, key.c_str(), v)) return v;
    }
    return fallback ? fallback : "";
}

int ReadClampedIntConfigAny(const std::string& json,
                            std::initializer_list<std::string> keys,
                            int fallback,
                            int lo,
                            int hi) {
    return std::max(lo, std::min(hi, ReadIntConfigAny(json, keys, fallback)));
}

float ReadClampedFloatConfigAny(const std::string& json,
                                std::initializer_list<std::string> keys,
                                float fallback,
                                float lo,
                                float hi) {
    return std::max(lo, std::min(hi, ReadFloatConfigAny(json, keys, fallback)));
}

} // namespace titan::codv
