#ifndef PX_SCENE_H
#define PX_SCENE_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === Static map sig, PXSC cache I/O, LoadDynamicRigidShape/RefreshDynamicLoadHeightField/LoadShapeByRange.

// 场景时间戳在目标进程里的偏移。两条 updater 只需要这 4 个字节判断"场景变没变",
// 用它代替把整个 9360 字节的 NpSceneT 跨进程搬过来。static_assert 保证它跟着
// px_structs.h 的布局走，改结构体不会静默读错地方。
inline constexpr uintptr_t kNpSceneTimestamp0Offset =
    offsetof(PhysX::NpSceneT, exts) + offsetof(PhysX::PrunerExtT, mTimestamp);
static_assert(kNpSceneTimestamp0Offset == SQManager + 0x2C,
              "NpSceneT/PrunerExtT layout changed; timestamp offset must follow");

inline uint64_t ComputeStaticMapSignature() {
    std::vector<PrunerPayload> objects = CollectAllStaticRigidActorShapes();
    if (objects.empty()) {
        return 0;
    }

    std::vector<uint64_t> keys{};
    keys.reserve(objects.size());
    (void)GetMeshData(
        objects,
        [&keys](const PhysX::ShapeDataT& shape_data) {
            if (shape_data.mType != PxGeometryType::eTRIANGLEMESH
                && shape_data.mType != PxGeometryType::eCONVEXMESH
                && shape_data.mType != PxGeometryType::eHEIGHTFIELD) {
                return true;
            }
            const uint64_t k = GetGeometryStableKey(shape_data);
            if (k > 0x10000ull) {
                keys.push_back(k);
            }
            return true;
        }
    );

    if (keys.empty()) {
        return 0;
    }
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    return Fnv1a64Words(keys);
}

inline std::vector<TriangleMeshData> CollectStaticCacheMeshes(uint32_t* out_empty_retry_promoted = nullptr) {
    std::vector<PrunerPayload> objects = CollectAllStaticRigidActorShapes();
    if (objects.empty()) {
        return {};
    }
    if (out_empty_retry_promoted != nullptr) {
        *out_empty_retry_promoted = 0;
    }

    return GetMeshData(
        objects,
        [out_empty_retry_promoted](const PhysX::ShapeDataT& shape_data) {
            (void)out_empty_retry_promoted;
            return EvaluateStaticWorldOccluder(shape_data) != StaticOccluderRejectReason::Keep;
        }
    );
}

inline bool SaveStaticCacheFile(uint64_t map_sig,
                                const std::vector<TriangleMeshData>& meshes,
                                std::string* out_path = nullptr) {
    auto& manager = GetStaticCacheManager();
    if (!manager.EnsureRootExists()) {
        return false;
    }
    const std::string path = manager.BuildPathForSig(map_sig);
    if (out_path != nullptr) {
        *out_path = path;
    }

    // 先写临时文件再 rename。原来是直接 "wb" 打开正式路径边算边写:这份缓存动辄
    // 几十 MB、要写好几秒,期间进程一旦崩了(或被 OOM kill / 用户强退),正式路径上
    // 就永久留着一份写了一半的残文件。下次启动读到它 → header 过了但数据段不全,
    // 甚至 mesh_count 是垃圾 → 直接崩在加载里。rename 在同一文件系统上是原子的,
    // 保证正式路径要么是上一份完整缓存、要么是这份完整缓存,不存在中间态。
    const std::string tmp_path = path + ".tmp";
    FILE* fp = std::fopen(tmp_path.c_str(), "wb");
    if (fp == nullptr) {
        return false;
    }

    PhysxCacheHeaderV1 header{};
    header.map_sig = map_sig;
    header.mesh_count = static_cast<uint32_t>(meshes.size());

    std::vector<PhysxCacheMeshRecordV1> records{};
    records.reserve(meshes.size());

    uint64_t data_offset = static_cast<uint64_t>(sizeof(PhysxCacheHeaderV1)
                          + sizeof(PhysxCacheMeshRecordV1) * meshes.size());
    for (const auto& mesh : meshes) {
        PhysxCacheMeshRecordV1 rec{};
        rec.unique_shape = mesh.UniqueKey1.Shape;
        rec.unique_actor = mesh.UniqueKey1.Actor;
        rec.unique2 = mesh.UniqueKey2;
        rec.geom_type = static_cast<uint32_t>(mesh.Type);
        rec.tx = mesh.Transform.p.x;
        rec.ty = mesh.Transform.p.y;
        rec.tz = mesh.Transform.p.z;
        rec.qx = mesh.Transform.q.x;
        rec.qy = mesh.Transform.q.y;
        rec.qz = mesh.Transform.q.z;
        rec.qw = mesh.Transform.q.w;
        rec.vertex_count = static_cast<uint32_t>(mesh.Vertices.size());
        rec.index_count = static_cast<uint32_t>(mesh.Indices.size());
        rec.data_offset = data_offset;
        data_offset += static_cast<uint64_t>(rec.vertex_count) * 3ull * sizeof(float);
        data_offset += static_cast<uint64_t>(rec.index_count) * sizeof(uint32_t);
        records.push_back(rec);
    }

    bool ok = std::fwrite(&header, sizeof(header), 1, fp) == 1;
    if (ok && !records.empty()) {
        ok = std::fwrite(records.data(), sizeof(PhysxCacheMeshRecordV1), records.size(), fp) == records.size();
    }

    for (size_t i = 0; ok && i < meshes.size(); ++i) {
        const auto& mesh = meshes[i];
        for (const auto& v : mesh.Vertices) {
            const float xyz[3] = {v.x, v.y, v.z};
            if (std::fwrite(xyz, sizeof(float), 3, fp) != 3) {
                ok = false;
                break;
            }
        }
        if (!ok) {
            break;
        }
        if (!mesh.Indices.empty()) {
            ok = std::fwrite(mesh.Indices.data(), sizeof(uint32_t), mesh.Indices.size(), fp) == mesh.Indices.size();
        }
    }

    // fflush + fsync 必须在 rename 之前: 否则 rename 落盘了而数据还在页缓存里,
    // 掉电/强杀之后正式路径指向的就是一份空洞文件 —— 正是我们要根除的状态。
    if (ok) {
        ok = std::fflush(fp) == 0;
        if (ok) {
            const int fd = fileno(fp);
            if (fd >= 0) {
                ok = fsync(fd) == 0;
            }
        }
    }
    std::fclose(fp);

    if (!ok) {
        std::remove(tmp_path.c_str());
        return false;
    }
    if (std::rename(tmp_path.c_str(), path.c_str()) != 0) {
        std::remove(tmp_path.c_str());
        return false;
    }
    return true;
}

inline bool LoadStaticCacheFile(uint64_t map_sig,
                                std::vector<TriangleMeshData>& out_meshes,
                                std::string* out_path = nullptr) {
    out_meshes.clear();
    auto& manager = GetStaticCacheManager();
    const std::string path = manager.BuildPathForSig(map_sig);
    if (out_path != nullptr) {
        *out_path = path;
    }
    if (!FileExists(path)) {
        return false;
    }

    FILE* fp = std::fopen(path.c_str(), "rb");
    if (fp == nullptr) {
        return false;
    }

    // 所有"文件本身坏了"的分支都必须走这里: 只 return false 而把残文件留在盘上,
    // 等于下次启动再读一次、再失败一次 —— 上游只在文件不存在时才重建,残文件会把
    // 这张图永久钉死在崩溃/无缓存状态。删掉才能让下一轮 ReadWrite 重建干净的一份。
    const auto discard_corrupt = [&](const char* reason) {
        std::fclose(fp);
        out_meshes.clear();
        std::remove(path.c_str());
        PhysxImportantLog("[Cache] corrupt PXSC removed sig=0x%llx reason=%s path=%s",
                          static_cast<unsigned long long>(map_sig),
                          reason,
                          path.c_str());
        return false;
    };

    PhysxCacheHeaderV1 header{};
    bool ok = std::fread(&header, sizeof(header), 1, fp) == 1;
    if (!ok || header.magic != 0x43535850 || header.version != 1 || header.map_sig != map_sig) {
        return discard_corrupt("bad header");
    }

    // mesh_count / vertex_count / index_count 直接来自磁盘文件,必须当成不可信输入。
    // 上一局如果是崩溃退出(而不是正常收尾),.PXSC 可能是写了一半的残文件;文件系统
    // 给回的尾部可能是零页也可能是垃圾。拿垃圾计数去 vector::resize 就是一次
    // 几十 GB 的分配 → 要么 bad_alloc 未捕获直接 std::terminate,要么 OOM 被 kill,
    // 表现就是"崩完重启、悬浮窗刚出来又崩",而且每次重启都崩(坏缓存一直在盘上)。
    // 复用驱动读路径同一套上限常量(px_mesh.h),不另立标准。
    {
        const uint64_t record_bytes =
            static_cast<uint64_t>(header.mesh_count) * sizeof(PhysxCacheMeshRecordV1);
        if (header.mesh_count > kPhysxCacheMaxMeshes || record_bytes > kPhysxMeshMaxBytes) {
            return discard_corrupt("mesh_count out of range");
        }
    }

    std::vector<PhysxCacheMeshRecordV1> records(header.mesh_count);
    if (header.mesh_count > 0) {
        ok = std::fread(records.data(), sizeof(PhysxCacheMeshRecordV1), records.size(), fp) == records.size();
    }
    if (!ok) {
        return discard_corrupt("record table truncated");
    }

    out_meshes.reserve(records.size());
    for (const auto& rec : records) {
        // 同上: 每条记录的顶点/索引数也是磁盘来的。这里再拦一道,坏文件直接整份作废
        // 走重建,而不是 resize 到天上去。索引数必须是 3 的倍数,否则这条记录本身
        // 就不是合法三角网格。
        if (rec.vertex_count > kPhysxMeshMaxElements ||
            rec.index_count > kPhysxMeshMaxElements ||
            static_cast<uint64_t>(rec.vertex_count) * sizeof(physx::PxVec3) > kPhysxMeshMaxBytes ||
            static_cast<uint64_t>(rec.index_count) * sizeof(uint32_t) > kPhysxMeshMaxBytes ||
            (rec.index_count % 3u) != 0u) {
            ok = false;
            break;
        }

        TriangleMeshData mesh{};
        mesh.UniqueKey1 = PrunerPayload{.Shape = rec.unique_shape, .Actor = rec.unique_actor};
        mesh.UniqueKey2 = rec.unique2;
        mesh.Type = static_cast<PxGeometryType>(rec.geom_type);
        mesh.Transform = physx::PxTransform(physx::PxVec3(rec.tx, rec.ty, rec.tz), physx::PxQuat(rec.qx, rec.qy, rec.qz, rec.qw));
        mesh.Vertices.resize(rec.vertex_count);
        mesh.Indices.resize(rec.index_count);

        for (uint32_t i = 0; i < rec.vertex_count; ++i) {
            float xyz[3]{};
            if (std::fread(xyz, sizeof(float), 3, fp) != 3) {
                ok = false;
                break;
            }
            mesh.Vertices[i] = physx::PxVec3(xyz[0], xyz[1], xyz[2]);
        }
        if (!ok) {
            break;
        }
        if (rec.index_count > 0) {
            if (std::fread(mesh.Indices.data(), sizeof(uint32_t), rec.index_count, fp) != rec.index_count) {
                ok = false;
                break;
            }
        }
        out_meshes.push_back(std::move(mesh));
    }

    if (!ok) {
        // 顶点/索引数据段没读全 —— 典型的"上一局崩在写缓存中途"残文件。
        return discard_corrupt("mesh payload truncated");
    }
    std::fclose(fp);
    return true;
}

inline std::string BuildWbcFallbackMapPath(uint32_t map_key) {
    char name[96]{};
    std::snprintf(name, sizeof(name),
                  "/data/adb/WBC/Model/glevel_%u.wbcmap", map_key);
    return name;
}

// Load the neutral map-key fallback only after our map-signature PXSC misses.
// The file is treated as untrusted input: every count, byte range, index and
// finite vertex is checked before it reaches Embree.
inline bool LoadWbcMapRange(FILE* fp,
                            uint32_t map_key,
                            uint64_t range_offset,
                            uint64_t range_size,
                            std::vector<TriangleMeshData>& out_meshes,
                            const char** out_reason) {
    out_meshes.clear();
    if (out_reason != nullptr) {
        *out_reason = "unknown";
    }
    if (fp == nullptr || map_key == 0 ||
        range_size < sizeof(WbcMapHeaderV1) ||
        range_offset > static_cast<uint64_t>(INT64_MAX) ||
        ::fseeko(fp, static_cast<off_t>(range_offset), SEEK_SET) != 0) {
        if (out_reason != nullptr) *out_reason = "bad range";
        return false;
    }
    const auto fail = [&](const char* reason) -> bool {
        out_meshes.clear();
        if (out_reason != nullptr) *out_reason = reason;
        return false;
    };

    WbcMapHeaderV1 header{};
    if (std::fread(&header, sizeof(header), 1, fp) != 1 ||
        std::memcmp(header.magic, "WBCMAP01", 8) != 0 ||
        header.version != 1 || header.map_key != map_key) {
        return fail("bad header");
    }
    if (header.mesh_count == 0 || header.mesh_count > kPhysxCacheMaxMeshes ||
        header.vertex_count > 60ull * 1000ull * 1000ull ||
        header.index_count > 180ull * 1000ull * 1000ull ||
        (header.index_count % 3ull) != 0) {
        return fail("header totals out of range");
    }

    out_meshes.reserve(static_cast<size_t>(header.mesh_count));
    uint64_t read_vertices = 0;
    uint64_t read_indices = 0;
    for (uint64_t mesh_index = 0; mesh_index < header.mesh_count; ++mesh_index) {
        WbcMapMeshHeaderV1 rec{};
        if (std::fread(&rec, sizeof(rec), 1, fp) != 1 ||
            rec.vertex_count < 3 || rec.index_count < 3 ||
            rec.vertex_count > kPhysxMeshMaxElements ||
            rec.index_count > kPhysxMeshMaxElements ||
            (rec.index_count % 3ull) != 0 ||
            rec.vertex_count > header.vertex_count - read_vertices ||
            rec.index_count > header.index_count - read_indices) {
            return fail("mesh counts out of range");
        }

        TriangleMeshData mesh{};
        mesh.Vertices.resize(static_cast<size_t>(rec.vertex_count));
        mesh.Indices.resize(static_cast<size_t>(rec.index_count));
        if (std::fread(mesh.Vertices.data(), sizeof(physx::PxVec3), mesh.Vertices.size(), fp) != mesh.Vertices.size() ||
            std::fread(mesh.Indices.data(), sizeof(uint32_t), mesh.Indices.size(), fp) != mesh.Indices.size()) {
            return fail("mesh payload truncated");
        }
        if (!ValidateMeshVertices(mesh.Vertices)) {
            return fail("non-finite vertex");
        }
        for (const uint32_t index : mesh.Indices) {
            if (index >= rec.vertex_count) {
                return fail("index out of range");
            }
        }

        // Stable synthetic keys are sufficient for an immutable fallback scene.
        const uint64_t stable_key = (static_cast<uint64_t>(map_key) << 32u) | (mesh_index + 1u);
        mesh.UniqueKey1 = PrunerPayload{stable_key, stable_key};
        mesh.UniqueKey2 = stable_key;
        mesh.Type = PxGeometryType::eTRIANGLEMESH;
        mesh.Transform = physx::PxTransform(physx::PxIdentity);
        out_meshes.push_back(std::move(mesh));
        read_vertices += rec.vertex_count;
        read_indices += rec.index_count;
    }

    const off_t final_pos = ::ftello(fp);
    const uint64_t expected_end = range_offset + range_size;
    const bool totals_ok = read_vertices == header.vertex_count &&
                           read_indices == header.index_count &&
                           final_pos >= 0 &&
                           static_cast<uint64_t>(final_pos) == expected_end;
    if (!totals_ok) {
        return fail("totals mismatch");
    }
    if (out_reason != nullptr) *out_reason = nullptr;
    return true;
}

inline bool LoadWbcBundleMapFile(uint32_t map_key,
                                 std::vector<TriangleMeshData>& out_meshes,
                                 std::string* out_path = nullptr) {
    constexpr const char* kBundlePath = "/data/adb/WBC/Model/models.wbcpak";
    FILE* fp = std::fopen(kBundlePath, "rb");
    if (fp == nullptr) {
        return false;
    }
    const auto reject = [&](const char* reason) -> bool {
        std::fclose(fp);
        out_meshes.clear();
        PhysxImportantLog("[Cache] WBCPAK rejected key=%u reason=%s path=%s",
                          map_key, reason, kBundlePath);
        return false;
    };

    struct stat st{};
    WbcMapBundleHeaderV1 header{};
    if (::fstat(fileno(fp), &st) != 0 ||
        st.st_size < static_cast<off_t>(sizeof(header)) ||
        std::fread(&header, sizeof(header), 1, fp) != 1 ||
        std::memcmp(header.magic, "WBCPAK1", 7) != 0 ||
        header.magic[7] != '\0' || header.version != 1 ||
        header.entry_size != sizeof(WbcMapBundleEntryV1) ||
        header.entry_count == 0 || header.entry_count > 4096 ||
        header.index_offset < sizeof(header) ||
        header.file_size != static_cast<uint64_t>(st.st_size)) {
        return reject("bad header");
    }
    const uint64_t index_bytes =
        static_cast<uint64_t>(header.entry_count) * sizeof(WbcMapBundleEntryV1);
    if (header.index_offset > header.file_size ||
        index_bytes > header.file_size - header.index_offset ||
        header.data_offset < header.index_offset + index_bytes ||
        header.data_offset > header.file_size ||
        header.index_offset > static_cast<uint64_t>(INT64_MAX) ||
        ::fseeko(fp, static_cast<off_t>(header.index_offset), SEEK_SET) != 0) {
        return reject("bad index range");
    }

    std::vector<WbcMapBundleEntryV1> entries(header.entry_count);
    if (std::fread(entries.data(), sizeof(WbcMapBundleEntryV1), entries.size(), fp) != entries.size()) {
        return reject("index truncated");
    }
    const WbcMapBundleEntryV1* selected = nullptr;
    uint32_t previous_key = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        if (entry.map_key == 0 || (i > 0 && entry.map_key <= previous_key) ||
            entry.data_offset < header.data_offset ||
            entry.data_offset > header.file_size ||
            entry.data_size < sizeof(WbcMapHeaderV1) ||
            entry.data_size > header.file_size - entry.data_offset) {
            return reject("invalid index entry");
        }
        previous_key = entry.map_key;
        if (entry.map_key == map_key) {
            selected = &entry;
        }
    }
    if (selected == nullptr) {
        std::fclose(fp);
        return false;
    }

    // Verify the exact raw WBCMAP slice before handing it to the unchanged
    // mesh parser. This catches incomplete transfers and bundle corruption.
    if (selected->data_offset > static_cast<uint64_t>(INT64_MAX) ||
        ::fseeko(fp, static_cast<off_t>(selected->data_offset), SEEK_SET) != 0) {
        return reject("payload seek failed");
    }
    uint64_t hash = 1469598103934665603ull;
    uint64_t remaining = selected->data_size;
    uint8_t buffer[64 * 1024];
    while (remaining > 0) {
        const size_t want = static_cast<size_t>(std::min<uint64_t>(remaining, sizeof(buffer)));
        if (std::fread(buffer, 1, want, fp) != want) {
            return reject("payload truncated");
        }
        hash = Fnv1a64Update(hash, buffer, want);
        remaining -= want;
    }
    if (hash != selected->fnv1a64) {
        return reject("payload hash mismatch");
    }

    const char* reason = nullptr;
    const bool ok = LoadWbcMapRange(fp, map_key,
                                    selected->data_offset, selected->data_size,
                                    out_meshes, &reason);
    std::fclose(fp);
    if (!ok) {
        PhysxImportantLog("[Cache] WBCPAK rejected key=%u reason=%s path=%s",
                          map_key, reason != nullptr ? reason : "parse failed", kBundlePath);
        return false;
    }
    if (out_path != nullptr) {
        *out_path = std::string(kBundlePath) + "#" + std::to_string(map_key);
    }
    return true;
}

inline bool LoadWbcLooseMapFile(uint32_t map_key,
                                std::vector<TriangleMeshData>& out_meshes,
                                std::string* out_path = nullptr) {
    const std::string path = BuildWbcFallbackMapPath(map_key);
    FILE* fp = std::fopen(path.c_str(), "rb");
    if (fp == nullptr) {
        return false;
    }
    struct stat st{};
    if (::fstat(fileno(fp), &st) != 0 || st.st_size < 0) {
        std::fclose(fp);
        return false;
    }
    const char* reason = nullptr;
    const bool ok = LoadWbcMapRange(fp, map_key, 0,
                                    static_cast<uint64_t>(st.st_size),
                                    out_meshes, &reason);
    std::fclose(fp);
    if (!ok) {
        PhysxImportantLog("[Cache] WBCMAP rejected key=%u reason=%s path=%s",
                          map_key, reason != nullptr ? reason : "parse failed", path.c_str());
        return false;
    }
    if (out_path != nullptr) {
        *out_path = path;
    }
    return true;
}

inline bool LoadWbcFallbackMapFile(uint32_t map_key,
                                   std::vector<TriangleMeshData>& out_meshes,
                                   std::string* out_path = nullptr) {
    if (map_key == 0) {
        out_meshes.clear();
        return false;
    }
    if (LoadWbcBundleMapFile(map_key, out_meshes, out_path)) {
        return true;
    }
    return LoadWbcLooseMapFile(map_key, out_meshes, out_path);
}
std::vector<TriangleMeshData> RefreshDynamicLoadHeightField(
        uint32_t& lastTimestamp,
        std::set<PrunerPayload>& UniqueKeySet,
        std::set<PrunerPayload>& HeightFieldSet,
        std::set<uint64_t>& HeightFieldSamplePtrSet,
        std::set<uint64_t>& RemoveHeightFieldKey
) {
    auto px_scene_arr_ptr = read<uint64_t>(GetPhysxInstancePtr() + 0x8);
    auto px_scene_ptr = read<uint64_t>(px_scene_arr_ptr);
    // 只要 exts[0].mTimestamp 这 4 个字节。整个 NpSceneT 是 9360 字节(mPad[0x2430]
    // + 两个 PrunerExtT), 原来每轮都跨进程搬一整份到栈上再取其中一个 uint32。
    const uint32_t scene_ts = read<uint32_t>(
        static_cast<uintptr_t>(px_scene_ptr) + kNpSceneTimestamp0Offset);
    // Same force-refresh when HF scene is empty (timestamp can stick at 0).
    if (!UniqueKeySet.empty() && scene_ts == lastTimestamp) {
        return std::vector<TriangleMeshData>{};
    }
    lastTimestamp = scene_ts;
    std::vector<PrunerPayload> mObjects = CollectAllHeightRigidActorShapes();
    std::set<PrunerPayload> newUnionKeySet(mObjects.begin(), mObjects.end());
    std::vector<PrunerPayload> newObjects;
    std::copy_if(mObjects.begin(), mObjects.end(), std::back_inserter(newObjects),[&UniqueKeySet, &HeightFieldSet](const PrunerPayload& obj) {
    // if current ptr not contains or current ptr is height field, load it data!
        return UniqueKeySet.find(obj) == UniqueKeySet.end() || HeightFieldSet.find(obj) != HeightFieldSet.end();
    });

    UniqueKeySet.insert(newObjects.begin(), newObjects.end());

    std::set<PrunerPayload> RemoveKey{};

    std::set_difference(UniqueKeySet.begin(), UniqueKeySet.end(),newUnionKeySet.begin(), newUnionKeySet.end(),std::inserter(RemoveKey, RemoveKey.begin()));
    for (const auto& key : RemoveKey) {
        UniqueKeySet.erase(key);
    }
    std::set<uint64_t> currentHeightFieldPtrSet{};
    // IDA sub_47BD70 / mesh path: keep geometry type == eHEIGHTFIELD (CMP #6).
    // There is NO RowScale==200 gate in anonx — that was a Titan invention that
    // dropped valid terrain HF on maps whose scale is not exactly 200.
    auto result = GetMeshData(newObjects,
                              [&HeightFieldSamplePtrSet, &currentHeightFieldPtrSet, &HeightFieldSet](const PhysX::ShapeDataT& shape_data) {
                                  if (shape_data.mType != PxGeometryType::eHEIGHTFIELD) {
                                      return true;  // remove non-HF from this scene
                                  }
                                  PhysX::PxHeightFieldGeometryT field_geometry =
                                      (PhysX::PxHeightFieldGeometryT&)shape_data.Shape.GetGeometry();
                                  HeightFieldSet.insert(shape_data.UniqueKey);
                                  auto ptr = (uint64_t)field_geometry.mHeightField;
                                  if (ptr == 0) {
                                      return true;
                                  }
                                  currentHeightFieldPtrSet.insert(ptr);
                                  // Already sampled this HF resource → skip re-expand.
                                  return !HeightFieldSamplePtrSet.insert(ptr).second;
                              }
    );
    std::set_difference(HeightFieldSamplePtrSet.begin(), HeightFieldSamplePtrSet.end(),currentHeightFieldPtrSet.begin(), currentHeightFieldPtrSet.end(),std::inserter(RemoveHeightFieldKey, RemoveHeightFieldKey.begin()));
    for (const auto& key : RemoveHeightFieldKey) {
        HeightFieldSamplePtrSet.erase(key);
    }
    return result;
}

/// <summary>
/// Load shape by range
/// </summary>
/// <param name="cache">Cache of shape position</param>
/// <param name="currentSceneObjects">Current embree scene objects</param>
/// <param name="willRemoveObjects">Will remove objects from embree scene</param>
/// <param name="currentPosition">Current position</param>
/// <param name="radius">Radius</param>
/// <param name="limit">Limit</param>
/// <param name="isDynamic">Is dynamic rigid</param>
std::vector<TriangleMeshData> LoadShapeByRange(
        uint32_t& lastTimestamp,
        std::unordered_map<PrunerPayload, physx::PxTransform, PrunerPayloadHash>& cache,
        std::set<PrunerPayload>& currentSceneObjects,
        std::set<PrunerPayload>& willRemoveObjects,
        std::unordered_map<PrunerPayload, uint64_t, PrunerPayloadHash>& alwaysCheckShape
) {
    auto px_scene_arr_ptr = read<uint64_t>(GetPhysxInstancePtr() + 0x8);
    auto px_scene_ptr = read<uint64_t>(px_scene_arr_ptr);
    // IDA SceneRange does not permanently idle when the BVH is empty.
    // If mTimestamp is stuck at 0 (or first pass collected nothing), the old
    // `ts == lastTimestamp` gate never re-ran collect → whole blocks of
    // buildings missing until process restart.
    // 同上：只读 4 字节时间戳，不再整份搬 9360 字节的 NpSceneT。
    const uint32_t scene_ts = read<uint32_t>(
        static_cast<uintptr_t>(px_scene_ptr) + kNpSceneTimestamp0Offset);
    const bool need_force = currentSceneObjects.empty() || cache.empty();
    if (!need_force && scene_ts == lastTimestamp) {
        return std::vector<TriangleMeshData>{};
    }
    lastTimestamp = scene_ts;
    std::vector<PrunerPayload> mObjects = CollectAllStaticRigidActorShapes();
    // 查询当前场景中未被缓存的 Shape，准备刷新缓存
    std::set<PrunerPayload> queryObjects{};
    std::set<PrunerPayload> mObjectsSet(mObjects.begin(), mObjects.end());
    for (const auto& obj : mObjectsSet) {
        if (cache.find(obj) == cache.end()) {
            queryObjects.insert(obj);
        }
    }

    std::set<uint64_t> queryActor{};
    for (const auto& obj : queryObjects) {
        queryActor.insert(obj.Actor);
    }

    std::unordered_map<uint64_t, PhysX::BodyT> actorPos{};
    std::unordered_map<uint64_t, PhysX::ShapeT> shapePos{};
    actorPos.reserve(queryActor.size());
    shapePos.reserve(queryObjects.size());

    std::vector<uint64_t> actorAddresses(queryActor.begin(), queryActor.end());
    std::vector<PhysX::BodyT> actorBodies{};
    BatchReadFixedObjects(actorAddresses, &actorBodies);
    for (size_t i = 0; i < actorAddresses.size(); ++i) {
        actorPos.emplace(actorAddresses[i], actorBodies[i]);
    }

    std::vector<PrunerPayload> queryObjectVec(queryObjects.begin(), queryObjects.end());
    std::vector<uint64_t> shapeAddresses{};
    shapeAddresses.reserve(queryObjectVec.size());
    for (const auto& obj : queryObjectVec) {
        shapeAddresses.push_back(obj.Shape);
    }
    std::vector<PhysX::ShapeT> shapes{};
    BatchReadFixedObjects(shapeAddresses, &shapes);
    for (size_t i = 0; i < shapeAddresses.size(); ++i) {
        shapePos.emplace(shapeAddresses[i], shapes[i]);
    }

// 更新未查询过的 Shape 的位置
    for (const auto& obj : queryObjectVec) {
        auto& body = actorPos[obj.Actor];
        auto& shape = shapePos[obj.Shape];
        physx::PxTransform GlobalPose = body.mRigid.mCore.mBodyToWorld * shape.ShapeCore.mCore.transform;
        cache[obj] = GlobalPose;
    }

    std::set<PrunerPayload> removeObjects{};
    std::vector<PrunerPayload> addObjects{};

// 移除当前已不在池中的 Shape
    for (auto it = cache.begin(); it != cache.end(); ) {
        if (mObjectsSet.find(it->first) == mObjectsSet.end()) {
            it = cache.erase(it);
        }
        else {
            ++it;
        }
    }


// anonx SceneRange: no self 2D distance gate — all static shapes enter the
// candidate set. sub_48347C then erases the 516/1024/flags0x08 viz fingerprint
// every cycle (not only on first add).
    std::set<PrunerPayload> result;
    for (const auto& [obj, pos] : cache) {
        (void)pos;
        result.insert(obj);
    }

    // Left the actor pool → remove.
    std::copy_if(currentSceneObjects.begin(), currentSceneObjects.end(),
                 std::inserter(removeObjects, removeObjects.begin()),
                 [&result](const PrunerPayload& obj) {
                     return result.find(obj) == result.end();
                 });

    // Re-read shapes for the full candidate set so sub_48347C blacklist can
    // evict already-attached viz meshes (old code only filtered addObjects).
    std::vector<PrunerPayload> result_vec(result.begin(), result.end());
    std::vector<uint64_t> all_shape_addrs;
    all_shape_addrs.reserve(result_vec.size());
    for (const auto& obj : result_vec) {
        all_shape_addrs.push_back(obj.Shape);
    }
    std::vector<PhysX::ShapeT> all_shapes{};
    BatchReadFixedObjects(all_shape_addrs, &all_shapes);
    std::unordered_map<uint64_t, PhysX::ShapeT> all_shape_pos{};
    all_shape_pos.reserve(all_shape_addrs.size());
    for (size_t i = 0; i < all_shape_addrs.size(); ++i) {
        all_shape_pos.emplace(all_shape_addrs[i], all_shapes[i]);
    }

    // keepers 与它们的几何键一次算完。以前这里和下面的“几何键刷新”循环各自
    // 重新构造一个 ShapeDataT probe —— 那结构里带 6 个 std::vector,每次构造+析构
    // 都是一轮堆操作,而静态 shape 一张图上万个:同一份数据被 EvaluateStaticWorld-
    // Occluder / GetGeometryStableKey 反复算两遍,纯白工。
    std::vector<PrunerPayload> keepers{};
    std::vector<uint64_t> keeper_keys{};
    keepers.reserve(result_vec.size());
    keeper_keys.reserve(result_vec.size());
    for (const auto& obj : result_vec) {
        const auto sit = all_shape_pos.find(obj.Shape);
        if (sit == all_shape_pos.end()) {
            if (currentSceneObjects.find(obj) != currentSceneObjects.end()) {
                removeObjects.insert(obj);
            }
            continue;
        }
        PhysX::ShapeDataT probe{};
        probe.Shape = sit->second;
        probe.m_shape_flags = sit->second.ShapeCore.mCore.mShapeFlags;
        probe.mType = sit->second.ShapeCore.getGeometryType();
        probe.UniqueKey = obj;
        if (EvaluateStaticWorldOccluder(probe) != StaticOccluderRejectReason::Keep) {
            // Geometry unsupported or sub_48347C blacklist.
            if (currentSceneObjects.find(obj) != currentSceneObjects.end()) {
                removeObjects.insert(obj);
            }
            alwaysCheckShape.erase(obj);
            continue;
        }
        keepers.push_back(obj);
        keeper_keys.push_back(GetGeometryStableKey(probe));
    }

    for (const auto& obj : removeObjects) {
        currentSceneObjects.erase(obj);
        alwaysCheckShape.erase(obj);
        willRemoveObjects.insert(obj);
    }

    // Expand when: (a) not yet in BVH, or (b) geometry key changed (breakable).
    // IDA SceneRange does not keep a "failed-once, never retry" gate — every
    // surviving candidate is eligible until successfully committed.
    // 入队展开 + 几何键刷新(可碎墙:mesh* 变了要重展)合成一趟,几何键用上面
    // 顺手算好的 keeper_keys。
    addObjects.clear();
    for (size_t ki = 0; ki < keepers.size(); ++ki) {
        const PrunerPayload& obj = keepers[ki];
        const uint64_t gkey = keeper_keys[ki];
        if (currentSceneObjects.find(obj) == currentSceneObjects.end()) {
            addObjects.push_back(obj);
            continue;
        }
        // Already attached: only re-expand if alwaysCheck records a different key.
        auto ac = alwaysCheckShape.find(obj);
        if (ac == alwaysCheckShape.end()) {
            // Attached but no key yet (legacy / partial state) — refresh once.
            addObjects.push_back(obj);
            alwaysCheckShape.insert({obj, gkey});
            continue;
        }
        if (ac->second != gkey) {
            ac->second = gkey;
            willRemoveObjects.insert(obj);
            currentSceneObjects.erase(obj);
            addObjects.push_back(obj);  // re-expand
        }
    }

    // filter return true = REMOVE from expansion list.
    auto res = GetMeshData(
            addObjects,
            [&alwaysCheckShape, &willRemoveObjects, &currentSceneObjects](const PhysX::ShapeDataT& shape_data) {
                const auto reject_reason = EvaluateStaticWorldOccluder(shape_data);
                if (reject_reason != StaticOccluderRejectReason::Keep) {
                    willRemoveObjects.insert(shape_data.UniqueKey);
                    currentSceneObjects.erase(shape_data.UniqueKey);
                    alwaysCheckShape.erase(shape_data.UniqueKey);
                    return true;
                }
                // Never skip expansion solely because alwaysCheck already has a
                // key: a prior expand may have failed (ValidateTransform / bad
                // verts) and left the shape absent from the BVH. Skipping then
                // permanently drops buildings on large/slow maps.
                // only skip if ALREADY in currentSceneObjects with same key.
                const auto findRes = alwaysCheckShape.find(shape_data.UniqueKey);
                const uint64_t geometry_key = GetGeometryStableKey(shape_data);
                if (findRes != alwaysCheckShape.end() &&
                    findRes->second == geometry_key &&
                    currentSceneObjects.find(shape_data.UniqueKey) != currentSceneObjects.end()) {
                    return true;  // live + unchanged
                }
                return false;  // must expand / re-expand
            }
    );

    // Commit membership + geometry key ONLY after a successful expand.
    // Matches IDA: only meshes that actually enter the embree scene are tracked.
    for (const auto& mesh : res) {
        currentSceneObjects.insert(mesh.UniqueKey1);
        const uint64_t gkey = mesh.UniqueKey2 != 0
            ? mesh.UniqueKey2
            : mesh.UniqueKey1.Shape;
        alwaysCheckShape[mesh.UniqueKey1] = gkey;
    }
    return res;
}


#endif // PX_SCENE_H
