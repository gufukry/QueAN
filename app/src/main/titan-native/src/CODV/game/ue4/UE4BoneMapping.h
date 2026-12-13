#pragma once

#include "../types.h"
#include "UE4Offsets.h"

namespace UE4::Skeleton {

inline FBoneData MakeBoneData(const int indices[Offsets::Limits::BoneSlotCount])
{
    FBoneData data{};
    data.HeadIndex = indices[0];
    data.NeckIndex = indices[1];
    data.PelvisIndex = indices[2];
    data.LeftShoulderIndex = indices[3];
    data.RightShoulderIndex = indices[4];
    data.LeftElbowIndex = indices[5];
    data.RightElbowIndex = indices[6];
    data.LeftHandIndex = indices[7];
    data.RightHandIndex = indices[8];
    data.LeftHipIndex = indices[9];
    data.RightHipIndex = indices[10];
    data.LeftKneeIndex = indices[11];
    data.RightKneeIndex = indices[12];
    data.LeftFootIndex = indices[13];
    data.RightFootIndex = indices[14];
    data.bValid = true;
    return data;
}


inline FBoneData MakeFemaleReaderFallback()
{
    static constexpr int Indices[Offsets::Limits::BoneSlotCount] = {
        8, 7, 65,
        21, 44,
        22, 45,
        23, 46,
        68, 72,
        69, 73,
        70, 74,
    };
    return MakeBoneData(Indices);
}

inline FBoneData MakeMaleReaderFallback()
{
    static constexpr int Indices[Offsets::Limits::BoneSlotCount] = {
        52, 51, 64,
        8, 30,
        9, 31,
        10, 32,
        67, 71,
        68, 72,
        69, 73,
    };
    return MakeBoneData(Indices);
}

} // namespace UE4::Skeleton
