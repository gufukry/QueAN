#pragma once

#include "reader.h"

#include <cmath>
#include <cstdint>

namespace titan::codv {

enum class TargetPreprocessClass : uint8_t {
    Ready,
    MissingPosition,
    CoordZero,
    CoordPlaceholder,
    Dead,
    TeamFiltered,
};

struct TargetRuntimeState {
    TargetPreprocessClass preprocess_reason = TargetPreprocessClass::MissingPosition;
    bool position_valid = false;
    bool hp_alive = false;
    bool team_filtered = false;

    bool Ready() const { return preprocess_reason == TargetPreprocessClass::Ready; }
};

inline bool IsPlaceholderCoord(const Vector3& pos) {
    // sub_48CA70 does not impose a 99,999 world-coordinate ceiling. Its only
    // special placeholder is z ~= -90000, handled by the same post-path gate.
    return pos.IsFinite() && std::fabs(pos.z + 90000.0f) < 1.0f;
}

inline bool IsCoordZeroLike(const Vector3& pos) {
    if (!pos.IsFinite()) return true;
    return std::fabs(pos.x) < 0.01f &&
           std::fabs(pos.y) < 0.01f &&
           std::fabs(pos.z) < 0.01f;
}

// FCharacterData 与 FRenderCharacterData 共用同一套判据（两者都提供
// HasValidPosition/Position/CurrentHp/TeamId）——单一实现，勿再复制成重载。
template <typename CharacterT>
inline TargetPreprocessClass PreprocessTarget(const CharacterT& cd,
                                              const FSelfData& self) {
    if (!cd.HasValidPosition()) {
        return TargetPreprocessClass::MissingPosition;
    }
    if (!cd.Position.IsFinite() || IsCoordZeroLike(cd.Position)) {
        return TargetPreprocessClass::CoordZero;
    }
    if (IsPlaceholderCoord(cd.Position)) {
        return TargetPreprocessClass::CoordPlaceholder;
    }
    if (cd.CurrentHp <= 0.0f) {
        return TargetPreprocessClass::Dead;
    }
    if (self.bValid && self.TeamId > 0 && cd.TeamId > 0 && self.TeamId == cd.TeamId) {
        return TargetPreprocessClass::TeamFiltered;
    }
    return TargetPreprocessClass::Ready;
}

// position_valid 复用 preprocess_reason, 避免重复算 IsCoordZeroLike / IsPlaceholderCoord。
inline bool PreprocessClassImpliesValidPosition(TargetPreprocessClass cls) {
    return cls != TargetPreprocessClass::MissingPosition &&
           cls != TargetPreprocessClass::CoordZero &&
           cls != TargetPreprocessClass::CoordPlaceholder;
}

template <typename CharacterT>
inline TargetRuntimeState BuildTargetRuntimeState(const CharacterT& cd,
                                                  const FSelfData& self) {
    TargetRuntimeState state;
    state.preprocess_reason = PreprocessTarget(cd, self);
    state.position_valid = PreprocessClassImpliesValidPosition(state.preprocess_reason);
    state.hp_alive = cd.CurrentHp > 0.0f;
    state.team_filtered =
        self.bValid && self.TeamId > 0 && cd.TeamId > 0 && self.TeamId == cd.TeamId;
    return state;
}

inline bool IsTargetUsableForRadar(const TargetRuntimeState& state) {
    // position_valid 已排除 MissingPosition/CoordZero/CoordPlaceholder，
    // hp_alive 已排除 Dead —— 剩下只可能是 Ready/TeamFiltered（雷达两者都画）。
    return state.position_valid && state.hp_alive;
}

} // namespace titan::codv
