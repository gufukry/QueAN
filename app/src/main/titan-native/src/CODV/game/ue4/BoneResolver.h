#pragma once

#include "../../memory/base_rw.h"
#include "UE4BoneMapping.h"
#include "../types.h"

#include <cstdint>

// 骨骼解析器:对外只暴露一个 ResolveBones。逐块对齐 ZEN sub_4BE464。
//
// 核心思路:
//   1. cache key = SkelMesh 资产的 FName 比较索引 (skel + UObject::NamePrivate, 4 字节 int)
//      所有共享同一个 SkelMesh 资源的 actor 会命中同一个缓存项, 命中 0 ioctl。
//   2. 第一次见到某个 fname id: 通过 USkeletalMesh::RefSkeletonBoneInfo
//      逐个 FMeshBoneInfo 解 FName 串, 与"骨骼名期望表"做大小写敏感 exact match。
//   3. 扫描结果按 ZEN 逐块处理 (见 BoneResolver.cpp SelectZenBoneData):
//      - 15 槽全命中且无 FName 解析失败 → verbatim (直接用扫到的 index);
//      - 否则用扫到的 index 对 male/female 两张参考表投票, 命中多的整表采用;
//      - 命中了骨骼名但 index 不匹配任何参考表 → 保留命中槽、其余填序号 (ZEN Table C)。
//   4. RefSkeleton 结构不可读 / 一个骨骼名都读不出 → 本帧无骨 (读失败即无骨)。
//      ZEN 不按 hero id 选性别, 因此这里不再有任何 hero 模板兜底。
//
// 火力 / 自瞄相关的武器表、recoil、ScopedAim 屏幕反 punch 不在此实现。
namespace BoneResolver {

// 主 API: 给定 mesh component 指针, 返回 15 个骨骼槽索引。
// 内部完成读 SkelMesh、查 FName cache、扫 RefSkeleton、ZEN 投票选表。
//
// 失败时返回 FBoneData{} (bValid=false), 调用方应停掉骨架绘制。
FBoneData ResolveBones(BaseRW* drv, uintptr_t mesh_component);

// 换局/重启时调用, 清空 SkelMesh→bone 缓存与重试节流表。
void ClearCaches();

} // namespace BoneResolver
