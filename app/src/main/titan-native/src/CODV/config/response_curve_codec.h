#pragma once
#include "config_json.h"
#include "json_writer.h"
#include "../runtime/aim_curve.h"

namespace titan::codv {
// Shared by the real config reader/writer and the host round-trip test.
inline void ReadResponseCurveConfig(const std::string& json, const std::string& prefix,
                                    AimResponseCurve& curve) {
    curve.enabled = ReadBoolConfig(json, (prefix + ".enabled").c_str(), curve.enabled);
    int old_count = 0;
    const bool legacy = ReadIntConfigOpt(json, (prefix + ".nodeCount").c_str(), old_count);
    bool bezier = curve.bezier;
    if (ReadBoolConfigOpt(json, (prefix + ".bezier").c_str(), bezier)) curve.bezier = bezier;
    else if (legacy) curve.bezier = false;
    curve.order = ReadClampedIntConfigAny(json, {prefix + ".order"}, curve.order, 1, 5);
    curve.node_count = ReadClampedIntConfigAny(json, {prefix + ".nodeCount"}, curve.node_count, 2, kAimCurveMaxNodes);
    for (int i = 0; i < kAimCurveMaxNodes; ++i) {
        const std::string suffix = std::to_string(i);
        curve.nodes_x[i] = ReadClampedFloatConfigAny(json, {prefix + ".x" + suffix}, curve.nodes_x[i], 0, 1);
        curve.nodes_y[i] = ReadClampedFloatConfigAny(json, {prefix + ".y" + suffix}, curve.nodes_y[i], 0, 1);
    }
    const char* keys[] = {"p1x", "p1y", "p2x", "p2y"};
    for (int i = 0; i < 4; ++i)
        curve.bezier_handles[i] = ReadClampedFloatConfigAny(json, {prefix + "." + keys[i]}, curve.bezier_handles[i], 0, 1);
    SanitizeAimCurve(curve);
}

inline void WriteResponseCurveConfig(FILE* f, const char* indent, const AimResponseCurve& curve, bool comma) {
    const std::string deeper = std::string(indent) + "  ";
    const char* row = deeper.c_str();
    JW::BeginObject(f, indent, "responseCurve");
    JW::Bool(f, row, "enabled", curve.enabled, true);
    JW::Bool(f, row, "bezier", curve.bezier, true);
    JW::Int(f, row, "order", curve.order, true);
    JW::Int(f, row, "nodeCount", curve.node_count, true);
    const char* keys[] = {"p1x", "p1y", "p2x", "p2y"};
    for (int i = 0; i < 4; ++i)
        std::fprintf(f, "%s\"%s\": %.9g,\n", row, keys[i], curve.bezier_handles[i]);
    for (int i = 0; i < kAimCurveMaxNodes; ++i) {
        std::fprintf(f, "%s\"x%d\": %.9g,\n", row, i, curve.nodes_x[i]);
        std::fprintf(f, "%s\"y%d\": %.9g%s\n", row, i, curve.nodes_y[i], i + 1 < kAimCurveMaxNodes ? "," : "");
    }
    JW::EndObject(f, indent, comma);
}
} // namespace titan::codv
