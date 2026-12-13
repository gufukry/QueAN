#ifndef PX_MESH_H
#define PX_MESH_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === Mesh caps, ValidateMeshVertices/Transform, GetMeshData (shape->triangles).

// 单次 mesh 缓冲区最大元素数上限。真实地图 mesh 极少超过 30 万顶点/三角形;
// 这里放宽到 2M 是防御性上限,任何超出必是 driver 读到跨页/野指针的垃圾字段
// (例如 mNbVertices 读到 0xaaaaaaaa),盲目 resize 会瞬间吃 24GB+ 内存 → 分配
// 失败或返回极端指针,后续 embree 消费时崩在 rtcSetNewGeometryBuffer 内部。
constexpr size_t kPhysxMeshMaxElements = 2u * 1024u * 1024u;
constexpr size_t kPhysxMeshMaxBytes = 128u * 1024u * 1024u;

// 一份 .PXSC 静态缓存里 mesh 记录条数的防御性上限。一张完整地图抽出来的静态
// occluder 通常几千条,10 万是留足余量的天花板。作用同上: 磁盘上的残缺/垃圾
// 文件不能把 mesh_count 变成 vector 的分配量。
constexpr uint32_t kPhysxCacheMaxMeshes = 100u * 1000u;

// Remote headers can disagree during a read or contain corrupt dimensions.
// Bound the expanded geometry before either allocating samples or indexing them.
inline bool ValidateHeightFieldCounts(uint32_t rows, uint32_t columns, size_t samples) {
    if (rows < 2 || columns < 2 || rows > kPhysxMeshMaxElements ||
        columns > kPhysxMeshMaxElements || samples > kPhysxMeshMaxElements) return false;
    const uint64_t required = uint64_t(rows) * columns;
    const uint64_t quads = uint64_t(rows - 1) * (columns - 1);
    return required <= samples && quads <= kPhysxMeshMaxElements / 6 &&
           quads <= kPhysxMeshMaxBytes / (4 * sizeof(physx::PxVec3) + 6 * sizeof(uint32_t));
}

template<typename T>
void AddReadVecScatter(uint64_t address, size_t size, std::vector<T>* vec)
{
    if (!size) return;
    // 拒绝 driver 读到的垃圾计数 (0xaaaa.., 0xffffffff 等) → 防止 vector::resize
    // 触发 GB 级分配 / 内存越界 / 后续 embree 消费野指针。
    if (size > kPhysxMeshMaxElements ||
        size > kPhysxMeshMaxBytes / sizeof(T)) {
        return;
    }
    vec->resize(size);
    if (physx_driver_read_memory(GetTargetPid(), address, vec->data(), sizeof(T) * size) != 1)
        vec->clear(); // A failed read is not an all-zero, apparently valid mesh.
}

// Sanity-only gates. IDA SceneRange/GetMeshData has no qlen / tight world-AABB
// reject — only drop NaN/Inf and extreme garbage from bad driver reads.
// The old qlen_sq∈(0.5,2) gate rejected denormalized BodyToWorld*shape quats
// and silently dropped whole buildings on some maps.
inline bool ValidateMeshVertices(const std::vector<physx::PxVec3>& vertices) {
    if (vertices.empty()) {
        return false;
    }
    // 500 km in cm — far beyond playable COD maps; only blocks wild pointer data.
    constexpr float kMaxCoord = 5e7f;
    size_t bad_count = 0;
    const size_t check_count = std::min(vertices.size(), static_cast<size_t>(8));
    for (size_t i = 0; i < check_count; ++i) {
        const auto& v = vertices[i];
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)
            || std::fabs(v.x) > kMaxCoord || std::fabs(v.y) > kMaxCoord || std::fabs(v.z) > kMaxCoord) {
            bad_count++;
        }
    }
    return bad_count <= check_count / 2;
}

inline bool ValidateTransform(const physx::PxTransform& t) {
    constexpr float kMaxPos = 5e7f;
    if (!std::isfinite(t.p.x) || !std::isfinite(t.p.y) || !std::isfinite(t.p.z)) {
        return false;
    }
    if (std::fabs(t.p.x) > kMaxPos || std::fabs(t.p.y) > kMaxPos || std::fabs(t.p.z) > kMaxPos) {
        return false;
    }
    if (!std::isfinite(t.q.x) || !std::isfinite(t.q.y) || !std::isfinite(t.q.z) || !std::isfinite(t.q.w)) {
        return false;
    }
    // Accept any finite non-zero quaternion. PhysX multiplies can leave |q| slightly
    // off unit; IDA never drops meshes for that. Only reject pure-zero (garbage).
    const float qlen_sq = t.q.x * t.q.x + t.q.y * t.q.y + t.q.z * t.q.z + t.q.w * t.q.w;
    return qlen_sq > 1.0e-8f;
}

template <class _Pr>
std::vector<TriangleMeshData> GetMeshData(
        std::vector<PrunerPayload>& objects,
        _Pr filter,
        bool isDynamic = false,
        bool autoTransform = true,
        const std::vector<PhysX::ShapeDataT>* preloaded = nullptr
) {
    std::vector<PhysX::ShapeDataT> ShapeDatas{};
    std::vector<TriangleMeshData> TriangleMeshDatas{};
    // Using index iteration instead of reference

    if (preloaded) ShapeDatas = *preloaded;
    else ShapeDatas.resize(objects.size());
    std::vector<PhysxBatchReadRequest> initial_reads;
    initial_reads.reserve(objects.size() * 2);
    for (size_t i = 0; !preloaded && i < objects.size(); i++)
    {
        auto obj = objects[i];
        ShapeDatas[i].UniqueKey = obj;
        initial_reads.push_back(PhysxBatchReadRequest{obj.Shape, &ShapeDatas[i].Shape, sizeof(PhysX::ShapeT)});
        initial_reads.push_back(PhysxBatchReadRequest{obj.Actor, &ShapeDatas[i].Actor, sizeof(PhysX::BodyT)});
    }
    BatchReadProcessMemory(initial_reads);

    for (auto& ShapeData : ShapeDatas)
    {
        ShapeData.m_shape_flags = ShapeData.Shape.ShapeCore.mCore.mShapeFlags;
        ShapeData.mType = ShapeData.Shape.ShapeCore.getGeometryType();
//printf("ShapeData.m_shape_flags %d, ShapeData.mType %d \n",ShapeData.m_shape_flags,ShapeData.mType);
    }

    ShapeDatas.erase(
            std::remove_if(ShapeDatas.begin(), ShapeDatas.end(), filter),ShapeDatas.end()
    );

    std::vector<PhysxBatchReadRequest> geometry_reads;
    geometry_reads.reserve(ShapeDatas.size());
    for (auto& ShapeData : ShapeDatas)
    {
        if (ShapeData.mType == PxGeometryType::eHEIGHTFIELD)
        {
            PhysX::PxHeightFieldGeometryT field_geometry = (PhysX::PxHeightFieldGeometryT&)ShapeData.Shape.GetGeometry();
            geometry_reads.push_back(PhysxBatchReadRequest{
                (uint64_t)field_geometry.mHeightField,
                &ShapeData.mHeightField,
                sizeof(PhysX::HeightFieldT)
            });
        }
        else if (ShapeData.mType == PxGeometryType::eCONVEXMESH)
        {
            PhysX::PxConvexMeshGeometryT convex_geometry = (PhysX::PxConvexMeshGeometryT&)ShapeData.Shape.GetGeometry();
            ShapeData.Scale = convex_geometry.Scale;
            geometry_reads.push_back(PhysxBatchReadRequest{
                (uint64_t)convex_geometry.ConvexMesh,
                &ShapeData.ConvexMesh,
                sizeof(PhysX::ConvexMeshT)
            });
        }
        else if (ShapeData.mType == PxGeometryType::eTRIANGLEMESH)
        {
            const PhysX::PxTriangleMeshGeometryT& triangle_geometry = (PhysX::PxTriangleMeshGeometryT&)ShapeData.Shape.GetGeometry();
            ShapeData.Scale = triangle_geometry.Scale;
            geometry_reads.push_back(PhysxBatchReadRequest{
                (uintptr_t)triangle_geometry.mTriangleMesh,
                &ShapeData.TriangleMesh,
                sizeof(PhysX::TriangleMeshT)
            });
        }
    }
    BatchReadProcessMemory(geometry_reads);

    for (auto& shapeData : ShapeDatas)
    {
        if (shapeData.mType == PxGeometryType::eCONVEXMESH)
        {
            auto nbPolygons = shapeData.ConvexMesh.HullData.PolygonsNb;
            auto mPolygons = (uint64_t)shapeData.ConvexMesh.HullData.mPolygons;
            if (nbPolygons == 0 || mPolygons == 0 ||
                (size_t)nbPolygons > kPhysxMeshMaxElements) {
                continue;
            }
            shapeData.polygons.resize(nbPolygons);
            if (!shapeData.polygons.empty()) {
                AddReadVecScatter<PhysX::HullPolygonDataT>(mPolygons, nbPolygons, &shapeData.polygons);
            }
        }
    }

    for (auto& ShapeData : ShapeDatas)
    {
        if (ShapeData.mType == PxGeometryType::eCONVEXMESH)
        {
            uint32_t indices_number = std::accumulate(ShapeData.polygons.begin(), ShapeData.polygons.end(), 0u,
                                                      [](uint32_t sum, const PhysX::HullPolygonDataT& polygon) {
                                                          return sum + polygon.mNbVerts;
                                                      });
            const uint64_t vtx_data = (uint64_t)ShapeData.ConvexMesh.HullData.getVertexData8();
            if (indices_number == 0 || vtx_data == 0 ||
                (size_t)indices_number > kPhysxMeshMaxElements) {
                continue;
            }
            ShapeData.ConvexIndices.reserve(indices_number);
            AddReadVecScatter<uint8_t>(vtx_data, indices_number, &ShapeData.ConvexIndices);
        }
        else  if (ShapeData.mType == PxGeometryType::eTRIANGLEMESH)
        {
        }
    }

    for (auto& ShapeData : ShapeDatas)
    {
        if (ShapeData.mType == PxGeometryType::eTRIANGLEMESH)
        {
            // 若 driver 读到跨页 (mNbVertices/mNbTriangles 是 0xaaaaaaaa 等),
            // 后续 embree::rtcSetNewGeometryBuffer 会在内部把巨大 buffer 分配交给
            // 未初始化 TLS 状态的分配器 → SIGSEGV 落在 rtcUpdateGeometryBuffer;
            // 这里直接把不合理 mesh 甩掉,等下一次 pool 刷新再读。
            const uint32_t nb_verts = ShapeData.TriangleMesh.mNbVertices;
            const uint32_t nb_tris = ShapeData.TriangleMesh.mNbTriangles;
            if (ShapeData.TriangleMesh.Vertices == nullptr ||
                ShapeData.TriangleMesh.mTriangles == nullptr ||
                nb_verts == 0 || nb_tris == 0 ||
                nb_verts > kPhysxMeshMaxElements ||
                nb_tris > kPhysxMeshMaxElements / 3) {
                continue;
            }
            // IDA sub_483654 @0x483f14: TBNZ W22,#1 → Flags bit1 = 16-bit index buffer.
            // After read, 16-bit indices are widened to u32 (USHLL @0x484074 / LDRH+STR W),
            // matching fingerprint idx_bytes = nb_tris*3*4.
            bool has16BitIndices = (ShapeData.TriangleMesh.Flags & 2U) != 0;
            AddReadVecScatter<physx::PxVec3>((uint64_t)ShapeData.TriangleMesh.Vertices, nb_verts, &ShapeData.Vertices);
            if (has16BitIndices)
            {
                AddReadVecScatter<uint16_t >((uint64_t)ShapeData.TriangleMesh.mTriangles, (size_t)nb_tris * 3, &ShapeData.SmallIndices);
            }
            else
            {
                AddReadVecScatter<uint32_t >((uint64_t)ShapeData.TriangleMesh.mTriangles, (size_t)nb_tris * 3, &ShapeData.Indices);
            }
        }
        else if (ShapeData.mType == PxGeometryType::eHEIGHTFIELD)
        {
            const uint32_t nb = ShapeData.mHeightField.mNbSamples;
            if (!ValidateHeightFieldCounts(ShapeData.mHeightField.mData.Rows,
                                          ShapeData.mHeightField.mData.Columns, nb) ||
                ShapeData.mHeightField.mData.mSamples == nullptr) {
                continue;
            }
            AddReadVecScatter((uint64_t)ShapeData.mHeightField.mData.mSamples, nb, &ShapeData.mSamples);
        }
        else if (ShapeData.mType == PxGeometryType::eCONVEXMESH)
        {
            const uint8_t nb_hull = ShapeData.ConvexMesh.HullData.HullVerticesNb;
            const physx::PxVec3* hull_ptr = ShapeData.ConvexMesh.HullData.getHullVertices();
            if (nb_hull == 0 || hull_ptr == nullptr) {
                continue;
            }
            AddReadVecScatter<physx::PxVec3>((uint64_t)hull_ptr, (size_t)nb_hull, &ShapeData.Vertices);
        }
    }

//#pragma omp parallel for
    for (int i = 0; i < ShapeDatas.size(); i++)
    {
        auto& ShapeData = ShapeDatas[i];
        if (ShapeData.mType == PxGeometryType::eTRIANGLEMESH && !ShapeData.SmallIndices.empty())
        {
            // sub_483654 scalar widen: LDRH W12,[src],#2 ; STR W12,[dst],#4
            // Output length in bytes = SmallIndices.size() * 4 = nb_tris*3*4.
            const size_t size = ShapeData.SmallIndices.size();
            ShapeData.Indices.resize(size);
            std::transform(
                    ShapeData.SmallIndices.begin(),
                    ShapeData.SmallIndices.end(),
                    ShapeData.Indices.begin(),
                    [](uint16_t val) { return static_cast<uint32_t>(val); }
            );
            ShapeData.SmallIndices.clear();
            ShapeData.SmallIndices.shrink_to_fit();
        }
    }

//#pragma omp parallel for

    for (int i = 0; i < ShapeDatas.size(); i++)
    {
        // 非 const: 顶点/索引直接从 ShapeData 搬进 TriangleMeshData 并即时释放源。
        // 原来这里全是拷贝, 整张静态地图的几何在函数里同时存在两份(ShapeDatas 一份 +
        // 返回值一份), 低内存机上就是 OOM / 大块分配抖动的来源。
        auto& ShapeDataItem = ShapeDatas[i];
        physx::PxTransform GlobalPose{};
        if (isDynamic) {
            GlobalPose = ShapeDataItem.Actor.mRigid.mCore.mBodyToWorld * ShapeDataItem.Actor.mRigid.mBodyToActor.getInverse();
        }
        else {
            GlobalPose = ShapeDataItem.Actor.mRigid.mCore.mBodyToWorld;
        }
        auto LocalPose = ShapeDataItem.Shape.ShapeCore.mCore.transform;
        auto CombinePose = GlobalPose * LocalPose;
        CombinePose.p = CombinePose.p/* + WorldLocation*/;//暂时不加
        auto UniqueKey = ShapeDataItem.UniqueKey;

        // 跨页读取可能导致 transform 数据损坏，跳过此 shape
        if (!ValidateTransform(CombinePose)) {
            continue;
        }

        if (ShapeDataItem.mType == PxGeometryType::eBOX){
            const PhysX::PxBoxGeometry& boxGeometry = (PhysX::PxBoxGeometry&)ShapeDataItem.Shape.GetGeometry();
            auto halfExtents = boxGeometry.mHalfExtents;

            physx::PxVec3 vertices[8];
            vertices[0] = physx::PxVec3(-halfExtents.x, -halfExtents.y, -halfExtents.z);
            vertices[1] = physx::PxVec3( halfExtents.x, -halfExtents.y, -halfExtents.z);
            vertices[2] = physx::PxVec3( halfExtents.x,  halfExtents.y, -halfExtents.z);
            vertices[3] = physx::PxVec3(-halfExtents.x,  halfExtents.y, -halfExtents.z);
            vertices[4] = physx::PxVec3(-halfExtents.x, -halfExtents.y,  halfExtents.z);
            vertices[5] = physx::PxVec3( halfExtents.x, -halfExtents.y,  halfExtents.z);
            vertices[6] = physx::PxVec3( halfExtents.x,  halfExtents.y,  halfExtents.z);
            vertices[7] = physx::PxVec3(-halfExtents.x,  halfExtents.y,  halfExtents.z);

            if (autoTransform) {
                for (int i = 0; i < 8; i++)
                {
                    vertices[i] = CombinePose.transform(vertices[i]);
                    //LOGD("vertices[%d]:%2f\n",i,vertices[i].x);
                }
            }
            uint32_t indices[] = {
                    // 前脸 (Z负方向)
                    0, 1, 2,  0, 2, 3,
                    // 后脸 (Z正方向)
                    4, 6, 5,  4, 7, 6,  // 这里修正了：4,6,5 改为 4,5,6

                    // 上脸 (Y正方向)
                    3, 2, 6,  3, 6, 7,
                    // 下脸 (Y负方向)
                    0, 4, 5,  0, 5, 1,

                    // 右脸 (X正方向)
                    1, 5, 6,  1, 6, 2,
                    // 左脸 (X负方向)
                    0, 3, 7,  0, 7, 4
            };

            TriangleMeshData mesh_data{};
            mesh_data.Vertices.assign(vertices, vertices + 8);
            mesh_data.Indices.assign(indices, indices + 36);
            mesh_data.Flags = ShapeDataItem.m_shape_flags;
            mesh_data.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            mesh_data.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            mesh_data.UniqueKey1 = UniqueKey;
            mesh_data.UniqueKey2 = UniqueKey.Shape;  // box has no standalone mesh*
            mesh_data.Type = PxGeometryType::eBOX;
            mesh_data.Transform = CombinePose;

//#pragma omp critical
            {
                TriangleMeshDatas.push_back(mesh_data);
            }
        }
        else if (ShapeDataItem.mType == PxGeometryType::eCAPSULE)
        {
            const PhysX::PxCapsuleGeometryT& capsuleGeometry = (const PhysX::PxCapsuleGeometryT&)ShapeDataItem.Shape.GetGeometry();
            const float radius = capsuleGeometry.mRadius;
            const float halfHeight = capsuleGeometry.mHalfHeight;
            const physx::PxVec3 halfExtents(halfHeight + radius, radius, radius);

            physx::PxVec3 vertices[8];
            vertices[0] = physx::PxVec3(-halfExtents.x, -halfExtents.y, -halfExtents.z);
            vertices[1] = physx::PxVec3( halfExtents.x, -halfExtents.y, -halfExtents.z);
            vertices[2] = physx::PxVec3( halfExtents.x,  halfExtents.y, -halfExtents.z);
            vertices[3] = physx::PxVec3(-halfExtents.x,  halfExtents.y, -halfExtents.z);
            vertices[4] = physx::PxVec3(-halfExtents.x, -halfExtents.y,  halfExtents.z);
            vertices[5] = physx::PxVec3( halfExtents.x, -halfExtents.y,  halfExtents.z);
            vertices[6] = physx::PxVec3( halfExtents.x,  halfExtents.y,  halfExtents.z);
            vertices[7] = physx::PxVec3(-halfExtents.x,  halfExtents.y,  halfExtents.z);

            if (autoTransform) {
                for (int i = 0; i < 8; i++) {
                    vertices[i] = CombinePose.transform(vertices[i]);
                }
            }

            uint32_t indices[] = {
                    0, 1, 2,  0, 2, 3,
                    4, 6, 5,  4, 7, 6,
                    3, 2, 6,  3, 6, 7,
                    0, 4, 5,  0, 5, 1,
                    1, 5, 6,  1, 6, 2,
                    0, 3, 7,  0, 7, 4
            };

            TriangleMeshData mesh_data{};
            mesh_data.Vertices.assign(vertices, vertices + 8);
            mesh_data.Indices.assign(indices, indices + 36);
            mesh_data.Flags = ShapeDataItem.m_shape_flags;
            mesh_data.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            mesh_data.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            mesh_data.UniqueKey1 = UniqueKey;
            mesh_data.Type = PxGeometryType::eCAPSULE;
            mesh_data.Transform = CombinePose;
            TriangleMeshDatas.push_back(mesh_data);

        }
        else if (ShapeDataItem.mType == PxGeometryType::eSPHERE)
        {
            const PhysX::PxSphereGeometryT& sphereGeometry = (const PhysX::PxSphereGeometryT&)ShapeDataItem.Shape.GetGeometry();
            const float radius = sphereGeometry.mRadius;

            physx::PxVec3 vertices[8];
            vertices[0] = physx::PxVec3(-radius, -radius, -radius);
            vertices[1] = physx::PxVec3( radius, -radius, -radius);
            vertices[2] = physx::PxVec3( radius,  radius, -radius);
            vertices[3] = physx::PxVec3(-radius,  radius, -radius);
            vertices[4] = physx::PxVec3(-radius, -radius,  radius);
            vertices[5] = physx::PxVec3( radius, -radius,  radius);
            vertices[6] = physx::PxVec3( radius,  radius,  radius);
            vertices[7] = physx::PxVec3(-radius,  radius,  radius);

            if (autoTransform) {
                for (int i = 0; i < 8; i++) {
                    vertices[i] = CombinePose.transform(vertices[i]);
                }
            }

            uint32_t indices[] = {
                    0, 1, 2,  0, 2, 3,
                    4, 6, 5,  4, 7, 6,
                    3, 2, 6,  3, 6, 7,
                    0, 4, 5,  0, 5, 1,
                    1, 5, 6,  1, 6, 2,
                    0, 3, 7,  0, 7, 4
            };

            TriangleMeshData mesh_data{};
            mesh_data.Vertices.assign(vertices, vertices + 8);
            mesh_data.Indices.assign(indices, indices + 36);
            mesh_data.Flags = ShapeDataItem.m_shape_flags;
            mesh_data.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            mesh_data.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            mesh_data.UniqueKey1 = UniqueKey;
            mesh_data.Type = PxGeometryType::eSPHERE;
            mesh_data.Transform = CombinePose;
            TriangleMeshDatas.push_back(mesh_data);

        }
        else if (ShapeDataItem.mType == PxGeometryType::eTRIANGLEMESH)
        {
            TriangleMeshData MeshData{};
            PhysX::PxMeshScale ScaleVal = ShapeDataItem.Scale;
            // 就地变换后整段搬走: 一张大地图 mesh 动辄几十万顶点, 原来要再分配一份
            // 等长缓冲逐点拷贝, 峰值内存翻倍且每个 shape 都是一次大块 malloc。
            for (auto& vertex : ShapeDataItem.Vertices)
            {
                vertex = ScaleVal.transform(vertex);
                if (autoTransform) {
                    vertex = CombinePose.transform(vertex);
                }
            }
            MeshData.Vertices = std::move(ShapeDataItem.Vertices);
            MeshData.Indices = std::move(ShapeDataItem.Indices);
            MeshData.Flags = ShapeDataItem.m_shape_flags;
            MeshData.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            MeshData.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            MeshData.UniqueKey1 = UniqueKey;
            // Geometry resource key (TriangleMesh*) for alwaysCheck / breakable refresh.
            MeshData.UniqueKey2 = reinterpret_cast<uint64_t>(
                ((const PhysX::PxTriangleMeshGeometryT&)ShapeDataItem.Shape.GetGeometry()).mTriangleMesh);
            MeshData.Type = PxGeometryType::eTRIANGLEMESH;
            MeshData.Transform = CombinePose;
//#pragma omp critical
            {
                if (ValidateMeshVertices(MeshData.Vertices)) {
                    TriangleMeshDatas.push_back(std::move(MeshData));
                }
            }
        }
        else if (ShapeDataItem.mType == PxGeometryType::eHEIGHTFIELD)
        {
            PhysX::PxHeightFieldGeometryT field_geometry = (PhysX::PxHeightFieldGeometryT&)ShapeDataItem.Shape.GetGeometry();

            auto NumRows = ShapeDataItem.mHeightField.mData.Rows;
            auto NumColumns = ShapeDataItem.mHeightField.mData.Columns;
            auto ColumnScale = field_geometry.ColumnScale;
            auto RowScale = field_geometry.RowScale;
            auto HeightScale = field_geometry.HeightScale;

            TriangleMeshData MeshData{};

            if (!ValidateHeightFieldCounts(NumRows, NumColumns, ShapeDataItem.mSamples.size()) ||
                !std::isfinite(ColumnScale) || !std::isfinite(RowScale) ||
                !std::isfinite(HeightScale) || ColumnScale <= 0 || RowScale <= 0 || HeightScale <= 0) {
                continue;
            }

            // 128x128 的高度场展开出 ~6.5 万顶点 / ~9.7 万索引。不 reserve 的话
            // 全靠 push_back 反复 realloc + 全量拷贝(约 17 次)，而这段是在
            // UpdateMesh 的写锁外但同一条后台线程上，白烧 CPU。
            {
                const size_t quads = static_cast<size_t>(NumRows - 1) *
                                     static_cast<size_t>(NumColumns - 1);
                MeshData.Vertices.reserve(quads * 4);
                MeshData.Indices.reserve(quads * 6);
            }

            for (uint32_t row = 0; row < NumRows - 1; row++) {
                for (uint32_t col = 0; col < NumColumns - 1; col++) {
                    uint32_t idx00 = row * NumColumns + col;
                    uint32_t idx10 = idx00 + 1;
                    uint32_t idx01 = idx00 + NumColumns;
                    uint32_t idx11 = idx01 + 1;


                    auto sample00 = ShapeDataItem.mSamples[idx00];
                    auto sample10 = ShapeDataItem.mSamples[idx10];
                    auto sample01 = ShapeDataItem.mSamples[idx01];
                    auto sample11 = ShapeDataItem.mSamples[idx11];
                    physx::PxVec3 v00, v10, v01, v11;
                    v00 = { row * RowScale, sample00.mHeight * HeightScale, col * ColumnScale };
                    v10 = { row * RowScale, sample10.mHeight * HeightScale, (col + 1) * ColumnScale };
                    v01 = { (row + 1) * RowScale, sample01.mHeight * HeightScale, col * ColumnScale };
                    v11 = { (row + 1) * RowScale, sample11.mHeight * HeightScale, (col + 1) * ColumnScale };

                    if (autoTransform)
                    {
                        v00 = CombinePose.transform(v00);
                        v10 = CombinePose.transform(v10);
                        v01 = CombinePose.transform(v01);
                        v11 = CombinePose.transform(v11);
                    }

                    MeshData.Vertices.push_back(v00);
                    MeshData.Vertices.push_back(v10);
                    MeshData.Vertices.push_back(v01);
                    MeshData.Vertices.push_back(v11);

                    size_t base_idx = (row * (NumColumns - 1) + col) * 4;

                    MeshData.Indices.push_back(base_idx);
                    MeshData.Indices.push_back(base_idx + 1);
                    MeshData.Indices.push_back(base_idx + 2);

                    MeshData.Indices.push_back(base_idx + 1);
                    MeshData.Indices.push_back(base_idx + 3);
                    MeshData.Indices.push_back(base_idx + 2);
                }
            }

            MeshData.Flags = ShapeDataItem.m_shape_flags;
            MeshData.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            MeshData.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            MeshData.UniqueKey1 = UniqueKey;
            MeshData.UniqueKey2 = (uint64_t)((PhysX::PxHeightFieldGeometryT&)ShapeDataItem.Shape.GetGeometry()).mHeightField;
            MeshData.Type = PxGeometryType::eHEIGHTFIELD;
            MeshData.Transform = CombinePose;

//#pragma omp critical
            {
                if (ValidateMeshVertices(MeshData.Vertices)) {
                    TriangleMeshDatas.push_back(std::move(MeshData));
                }
            }

        }
        else if (ShapeDataItem.mType == PxGeometryType::eCONVEXMESH)
        {
//凸包网格
//PxConvexMeshGeometryT convex_geometry = (PxConvexMeshGeometryT&)ShapeDataItem.Shape.GetGeometry();
            const PhysX::PxMeshScale ScaleVal = ShapeDataItem.Scale;
            const uint8_t nbVertices = ShapeDataItem.ConvexMesh.HullData.HullVerticesNb;
            const uint8_t nbPolygons = ShapeDataItem.ConvexMesh.HullData.PolygonsNb;
            TriangleMeshData MeshData{};
            MeshData.Vertices = std::move(ShapeDataItem.Vertices);
            const size_t vertexCount = MeshData.Vertices.size();
            for (size_t i = 0; i < vertexCount; i++) {
                MeshData.Vertices[i] = ScaleVal.transform(MeshData.Vertices[i]);
                if (autoTransform) {
                    MeshData.Vertices[i] = CombinePose.transform(MeshData.Vertices[i]);
                }
            }
            for (const auto& polygon : ShapeDataItem.polygons) {
                if (polygon.mNbVerts < 3) continue;
                for (uint16_t j = 0; j < polygon.mNbVerts - 2; j++) {
                    uint32_t index_idx0 = polygon.mVRef8 + 0;
                    uint32_t index_idx1 = polygon.mVRef8 + j + 1;
                    uint32_t index_idx2 = polygon.mVRef8 + j + 2;

                    if (index_idx0 >= ShapeDataItem.ConvexIndices.size() || index_idx2 >= ShapeDataItem.ConvexIndices.size()) continue;
                    uint32_t idx0 = ShapeDataItem.ConvexIndices[index_idx0];
                    uint32_t idx1 = ShapeDataItem.ConvexIndices[index_idx1];
                    uint32_t idx2 = ShapeDataItem.ConvexIndices[index_idx2];

                    MeshData.Indices.push_back(idx0);
                    MeshData.Indices.push_back(idx1);
                    MeshData.Indices.push_back(idx2);
                }
            }
            MeshData.Flags = ShapeDataItem.m_shape_flags;
            MeshData.QueryFilterData = ShapeDataItem.Shape.ShapeCore.QueryFilterData;
            MeshData.SimulationFilterData = ShapeDataItem.Shape.ShapeCore.SimulationFilterData;
            MeshData.UniqueKey1 = UniqueKey;
            MeshData.UniqueKey2 = reinterpret_cast<uint64_t>(
                ((const PhysX::PxConvexMeshGeometryT&)ShapeDataItem.Shape.GetGeometry()).ConvexMesh);
            MeshData.Type = PxGeometryType::eCONVEXMESH;
            MeshData.Transform = CombinePose;

//if (MeshData.QueryFilterData.word3 > 100) {
//#pragma omp critical
            {
                if (ValidateMeshVertices(MeshData.Vertices)) {
                    TriangleMeshDatas.push_back(std::move(MeshData));
                }
            }
// }
        }
    }
/*
for (auto& meshData : TriangleMeshDatas) {
    MeshPatcher::GetInstance()->PatchMesh(meshData);
}
*/
    return TriangleMeshDatas;
}


#endif // PX_MESH_H
