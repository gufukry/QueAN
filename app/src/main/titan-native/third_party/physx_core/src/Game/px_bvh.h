#ifndef PX_BVH_H
#define PX_BVH_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === embree VisibleScene, Throttler, VisibleCheck worker threads, LineTrace raycast.

#include "rtcore.h"


namespace Physics {

    using namespace physx;
    using namespace std;

    static auto prunerPayloadExtractor = [](const TriangleMeshData& mesh) -> PrunerPayload {
        return mesh.UniqueKey1;
    };

    static auto int64Extractor = [](const TriangleMeshData& mesh) -> uint64_t {
        return mesh.UniqueKey2;
    };

    static auto normal64Extractor = [](const TriangleMeshData& mesh) -> uint64_t {
        return (uint64_t)rand();
    };

    static void embreeErrorFunction(void* userPtr, RTCError code, const char* str) {
        printf("[DEBUG] Embree Error [%d]: %s \n", code, str);
    }

    template <typename T, typename Hash>
    class VisibleScene
    {
    public:
        using KeyExtractor = T(*)(const TriangleMeshData&);
        std::vector<std::shared_ptr<TriangleMeshData>> GetMeshDatas() const {
            std::shared_lock<std::shared_mutex> lock(scene_mutex_);
            return mesh_datas;
        }
        VisibleScene(KeyExtractor keyExtractor,
                     RTCSceneFlags scene_flags = RTC_SCENE_FLAG_DYNAMIC,
                     RTCBuildQuality build_quality = RTC_BUILD_QUALITY_LOW,
                     PhysxSceneLayer layer = PhysxSceneLayer::Static) :
                getKey(keyExtractor),
                scene_flags_(scene_flags),
                build_quality_(build_quality),
                layer_(layer) {
            // IDA SceneManager init configures Embree with threads=1 (single
            // worker). Spawning multi-thread pools per VisibleScene oversubscribes
            // Android cores and steals time from mesh upload / render.
            this->device = rtcNewDevice("threads=1");
            rtcSetDeviceErrorFunction(device, embreeErrorFunction, nullptr);
            this->scene = rtcNewScene(device);
            //rtcSetDeviceProperty(device, RTC_DEVICE_PROPERTY_TASKING_SYSTEM, 1); // USE TBB
            rtcSetSceneBuildQuality(scene, build_quality_);
            rtcSetSceneFlags(scene, scene_flags_);
            rtcCommitScene(this->scene);
        }

        ~VisibleScene() {
            std::unique_lock<std::shared_mutex> lock(scene_mutex_);
            mesh_datas.clear();
            if (scene) {
                rtcReleaseScene(scene);
                scene = nullptr; // 避免重复释放
            }
            if (device) {
                rtcReleaseDevice(device);
                device = nullptr; // 避免重复释放
            }
        }

        // IDA embree attach path (sub_4734CC → expanded mesh → rtc) does NOT strip
        // near-zero-area triangles. The old area_sq < 1e-12 filter was a Titan-only
        // rewrite that could drop thin DynamicRigid smoke/wall tris and desync BVH
        // topology from the reference. Only drop hard-invalid index triplets that
        // embree would reject (duplicate indices / OOB).
        static void FilterDegenerateTriangles(TriangleMeshData& mesh) {
            const size_t tri_count = mesh.Indices.size() / 3;
            const size_t vert_count = mesh.Vertices.size();
            size_t write_index = 0;
            for (size_t t = 0; t < tri_count; ++t) {
                const uint32_t i0 = mesh.Indices[t * 3 + 0];
                const uint32_t i1 = mesh.Indices[t * 3 + 1];
                const uint32_t i2 = mesh.Indices[t * 3 + 2];
                if (i0 == i1 || i1 == i2 || i0 == i2) {
                    continue;
                }
                if (i0 >= vert_count || i1 >= vert_count || i2 >= vert_count) {
                    continue;
                }
                mesh.Indices[write_index++] = i0;
                mesh.Indices[write_index++] = i1;
                mesh.Indices[write_index++] = i2;
            }
            mesh.Indices.resize(write_index);
        }

        // embree 的 RTC_FORMAT_FLOAT3 顶点缓冲不是"12 字节读 12 字节"。它的三角形
        // 构建/求交内核按 16 字节向量载入每个顶点(ARM64 上就是 `LDR W8,[X8,#12]`
        // 取第 4 个 word 后丢弃),所以 **最后一个顶点之后必须还有 >= 4 字节可读**。
        // 官方文档原文: "the buffer must be padded at the end, such that the last
        // vertex can be read as a 16-byte value"。
        //
        // std::vector<PxVec3> 的 data() 后面没有这份 padding: PxVec3 是 12 字节,
        // n 个顶点就是 n*12 字节。当 scudo 的 secondary 分配器(> 128KB 的大 mesh
        // 走 mmap)把这块缓冲**恰好贴着 guard page 结尾**放置时,尾顶点的第 16 字节
        // 就落在 PROT_NONE 上 → SIGSEGV / SEGV_ACCERR。
        //
        // 实战 tombstone(2026-07-31 20:01, TitanReader tid=25440)正是这一发:
        //   vertex_buf = 0x771785db40, count = 0x1F10, stride = 0xC
        //   0x771785db40 + 0xC*0x1F10 = 0x7717875000  ← 缓冲末尾
        //   memory map: ...-0x17874fff rw- [scudo:secondary] | 0x17875000-... ---
        //   MADD x8 = base + 0xC*0x1F0F = 0x7717874FF4 (末顶点)
        //   LDR  W8,[x8,#12] → 0x7717875000 = guard page = fault addr
        // 也就是说 **只有当 count*12 恰好是页对齐、且下一页是 guard 时才崩**,
        // 所以它表现为"打着打着突然崩 / 换张图才崩 / 有人从来不崩"的偶发性,
        // 而不是必崩。0x1F10*0xC = 0x174C0,正好整页收尾。
        //
        // 修法: 建 geometry 前给顶点数组尾部追加一个哨兵顶点,把 itemCount 仍然
        // 传真实顶点数。多出来的这 12 字节让末顶点的第 16 字节永远落在自己的堆块
        // 里。哨兵不进 BVH(itemCount 没算它、也没有索引引用它),几何/拓扑与
        // 参考实现逐字节一致,不是算法偏离。
        static void PadVertexBufferForEmbree(TriangleMeshData& mesh) {
            if (mesh.Vertices.empty()) {
                return;
            }
            // 复制末顶点而非塞 0: 万一将来有代码越界读到它,拿到的是合法坐标而不是
            // 把 AABB 拉到原点的 (0,0,0)。
            mesh.Vertices.push_back(mesh.Vertices.back());
        }

        static bool HasValidAABB(const TriangleMeshData& mesh) {
            if (mesh.Vertices.empty()) {
                return false;
            }
            float min_x = mesh.Vertices[0].x;
            float max_x = min_x;
            float min_y = mesh.Vertices[0].y;
            float max_y = min_y;
            float min_z = mesh.Vertices[0].z;
            float max_z = min_z;
            for (const auto& v : mesh.Vertices) {
                min_x = std::min(min_x, v.x);
                max_x = std::max(max_x, v.x);
                min_y = std::min(min_y, v.y);
                max_y = std::max(max_y, v.y);
                min_z = std::min(min_z, v.z);
                max_z = std::max(max_z, v.z);
            }
            return (max_x - min_x) > 1.0e-6f ||
                   (max_y - min_y) > 1.0e-6f ||
                   (max_z - min_z) > 1.0e-6f;
        }

        void UpdateMesh(
                vector<TriangleMeshData>&& willAddMeshs,
                const set<T>& RemoveKey
        ){
            // 尺寸校验 / 退化三角剔除 / AABB 检查全是纯本地计算(只碰传进来的
            // mesh 自身,不碰 scene / mesh_datas / geometry_id_map)。放在写锁里
            // 就是让 nice19 的后台线程握着独占锁做全索引 + 全顶点遍历,
            // 而 30~240Hz 的 reader 线程和渲染线程在读锁上排队 —— 典型优先级反转。
            // 这里先在锁外过一遍,锁内只留 detach/attach/commit。
            willAddMeshs.erase(
                    remove_if(
                            willAddMeshs.begin(), willAddMeshs.end(),
                            [](TriangleMeshData& mesh) {
                                if (mesh.Vertices.empty() || mesh.Indices.empty()) {
                                    return true;
                                }
                                if (mesh.Indices.size() % 3 != 0 ||
                                    mesh.Indices.size() / 3 > 999999 ||
                                    mesh.Vertices.size() > 1000000) {
                                    return true;
                                }
                                FilterDegenerateTriangles(mesh);
                                return mesh.Indices.size() < 3 || !HasValidAABB(mesh);
                            }
                    ),
                    willAddMeshs.end()
            );

            // 几何体的构建整段挪到锁外。rtcNewGeometry / rtcSetSharedGeometryBuffer /
            // rtcCommitGeometry 只碰 geometry 与 device,不碰 scene —— 而
            // rtcCommitGeometry 正是"给这块 mesh 建 BVH",一张静态地图几十万三角形
            // 就是这里最重的一段。原来它整个在独占写锁里跑,而持锁的是 nice19 后台
            // 线程:渲染线程/自瞄线程的每条 raycast 都要等这个被降权的线程建完树。
            // 锁里现在只剩 detach / attach / rtcCommitScene。
            struct PendingGeometry {
                T key;
                RTCGeometry geom;
                shared_ptr<TriangleMeshData> mesh;
            };
            vector<PendingGeometry> pending;
            pending.reserve(willAddMeshs.size());
            for (auto& mesh : willAddMeshs) {
                T key = getKey(mesh);
                auto mesh_copy = make_shared<TriangleMeshData>(std::move(mesh));
                // 真实顶点数必须在追加哨兵之前取: 传给 embree 的 itemCount 是这个数,
                // 哨兵只负责给末顶点的 16 字节读兜底,不参与几何。
                const size_t vertex_count = mesh_copy->Vertices.size();
                PadVertexBufferForEmbree(*mesh_copy);
                RTCGeometry geom = rtcNewGeometry(device, RTC_GEOMETRY_TYPE_TRIANGLE);
                if (geom == nullptr) {
                    break;
                }
                rtcSetSharedGeometryBuffer(geom,
                                           RTC_BUFFER_TYPE_VERTEX,
                                           0,
                                           RTC_FORMAT_FLOAT3,
                                           mesh_copy->Vertices.data(),
                                           0,
                                           sizeof(physx::PxVec3),
                                           vertex_count);
                rtcSetSharedGeometryBuffer(geom,
                                           RTC_BUFFER_TYPE_INDEX,
                                           0,
                                           RTC_FORMAT_UINT3,
                                           mesh_copy->Indices.data(),
                                           0,
                                           3 * sizeof(uint32_t),
                                           mesh_copy->Indices.size() / 3);
                rtcSetGeometryUserData(geom, mesh_copy.get());
                rtcCommitGeometry(geom);
                pending.push_back(PendingGeometry{key, geom, std::move(mesh_copy)});
            }

            // 声明在锁之前 = 析构在解锁之后。退休 mesh 每个都带着几十万顶点/索引的
            // 堆缓冲,一次大批替换要释放上百 MB;放在写锁里 free 等于让所有 raycast
            // (每帧每个敌人)陪着等 free。
            vector<shared_ptr<TriangleMeshData>> retired_meshes;

            std::unique_lock<std::shared_mutex> lock(scene_mutex_);
            for (auto& key : RemoveKey) {
                if (geometry_id_map.find(key) != geometry_id_map.end()) {
                    auto geometry_id = geometry_id_map[key];
                    rtcDetachGeometry(scene, geometry_id);
                    geometry_id_map.erase(key);
                }
            }

            // 被替换的旧 mesh 先在这里一次性清掉:原来是"每加一个 mesh 就把整个
            // mesh_datas 扫两遍"(收集一遍 + remove_if 一遍),一次静态地图批量替换
            // 是几千 × 几千 = 上千万次 getKey/比较,全在独占写锁里,raycast 全程排队。
            // 现在换成:先算出这批要下架的 key 集合,单趟扫完。
            std::unordered_set<T, Hash> replaced_keys{};
            replaced_keys.reserve(pending.size() + RemoveKey.size());
            for (const auto& item : pending) {
                replaced_keys.insert(item.key);
            }
            for (const auto& key : RemoveKey) {
                replaced_keys.insert(key);
            }
            for (const auto& item : pending) {
                auto existing = geometry_id_map.find(item.key);
                if (existing != geometry_id_map.end()) {
                    rtcDetachGeometry(scene, existing->second);
                    geometry_id_map.erase(existing);
                }
            }
            if (!mesh_datas.empty() && !replaced_keys.empty()) {
                for (const auto& mesh : mesh_datas) {
                    if (mesh && replaced_keys.find(this->getKey(*mesh)) != replaced_keys.end()) {
                        retired_meshes.push_back(mesh);
                    }
                }
                mesh_datas.erase(
                        remove_if(
                                mesh_datas.begin(), mesh_datas.end(),
                                [this, &replaced_keys](const shared_ptr<TriangleMeshData>& mesh) {
                                    return !mesh ||
                                           replaced_keys.find(this->getKey(*mesh)) != replaced_keys.end();
                                }
                        ),
                        mesh_datas.end()
                );
            }


            // add geometry —— 锁内只剩挂载。几何体与它的 BVH 已经在锁外建好了。
            for (auto& item : pending) {
                // 同一批里出现重复 key(罕见): 上一份刚 push 进去, 这里补一次下架,
                // 免得旧 geom 永远留在 scene 里。
                auto existing = geometry_id_map.find(item.key);
                if (existing != geometry_id_map.end()) {
                    rtcDetachGeometry(scene, existing->second);
                    geometry_id_map.erase(existing);
                    for (const auto& old_mesh : mesh_datas) {
                        if (old_mesh && this->getKey(*old_mesh) == item.key) {
                            retired_meshes.push_back(old_mesh);
                        }
                    }
                    mesh_datas.erase(
                            remove_if(
                                    mesh_datas.begin(), mesh_datas.end(),
                                    [this, &item](const shared_ptr<TriangleMeshData>& old_mesh) {
                                        return old_mesh && this->getKey(*old_mesh) == item.key;
                                    }
                            ),
                            mesh_datas.end()
                    );
                }

                mesh_datas.push_back(item.mesh);
                uint32_t geometry_id = 0;
                try {
                    geometry_id = rtcAttachGeometry(scene, item.geom);
                }
                catch (...) {
                    printf( "Error attach geom.\n");
                    rtcReleaseGeometry(item.geom);
                    item.geom = nullptr;
                    mesh_datas.pop_back();
                    break;
                }
                rtcReleaseGeometry(item.geom);
                item.geom = nullptr;
                geometry_id_map[item.key] = geometry_id;
            }

            if (!pending.empty() || !RemoveKey.empty()) {
                rtcCommitScene(scene);
                // 几何真的变了 —— 作废上层可见性缓存（对方 qword_180EB4D88）。
                PhysxBumpLayerGeneration(layer_);
            }

            lock.unlock();

            // attach 失败提前 break 时,剩下的 geom 还没交给 scene,在这里释放,
            // 顺带保证 pending 里持有的 mesh 引用不是在写锁里销毁。
            for (auto& item : pending) {
                if (item.geom != nullptr) {
                    rtcReleaseGeometry(item.geom);
                    item.geom = nullptr;
                }
            }
        }

        void ClearAll() {
            std::unique_lock<std::shared_mutex> lock(scene_mutex_);
            if (scene == nullptr) {
                return;
            }
            const bool had_geometry = !geometry_id_map.empty() || !mesh_datas.empty();
            if (!had_geometry) {
                return;
            }
            for (const auto& kv : geometry_id_map) {
                rtcDetachGeometry(scene, kv.second);
            }
            geometry_id_map.clear();
            ClearAndReleaseVector(mesh_datas);
            rtcCommitScene(scene);
            PhysxBumpLayerGeneration(layer_);
        }

        RTCRayHit Raycast(physx::PxVec3& origin, physx::PxVec3& target, float tnear_cm = 0.0f,
                         bool* out_available = nullptr)
        {
            // Existing control/anti-flash callers retain blocking semantics.
            // Render explicitly requests try-lock and must propagate unavailable,
            // not cache a fabricated clear ray while rtcCommitScene holds the lock.
            std::shared_lock<std::shared_mutex> lock(scene_mutex_, std::defer_lock);
            if (out_available) {
                *out_available = lock.try_lock();
            } else {
                lock.lock();
            }
            RTCRayHit rayhit{};
            rayhit.ray.tfar = -1.0f;
            rayhit.hit.geomID = RTC_INVALID_GEOMETRY_ID;
            rayhit.hit.primID = RTC_INVALID_GEOMETRY_ID;
            for (unsigned int i = 0; i < RTC_MAX_INSTANCE_LEVEL_COUNT; ++i) {
                rayhit.hit.instID[i] = RTC_INVALID_GEOMETRY_ID;
            }
            if (!lock.owns_lock()) return rayhit;
            try {
                if (!std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z) ||
                    !std::isfinite(target.x) || !std::isfinite(target.y) || !std::isfinite(target.z)) {
                    return rayhit;
                }

                const float dx = target.x - origin.x;
                const float dy = target.y - origin.y;
                const float dz = target.z - origin.z;
                const float dir_len_sq = dx * dx + dy * dy + dz * dz;
                if (!std::isfinite(dir_len_sq) || dir_len_sq < 1.0e-12f) {
                    return rayhit;
                }
                const float dir_length = std::sqrt(dir_len_sq);
                if (!std::isfinite(dir_length) || !(dir_length > 0.0f)) {
                    return rayhit;
                }

                rayhit.ray.org_x = origin.x;
                rayhit.ray.org_y = origin.y;
                rayhit.ray.org_z = origin.z;
                float ray_tnear = 0.0f;
                if (std::isfinite(tnear_cm) && tnear_cm > 0.0f) {
                    ray_tnear = std::min(tnear_cm, std::max(0.0f, dir_length - 1.0f));
                }
                rayhit.ray.tnear = ray_tnear;
                rayhit.ray.dir_x = dx / dir_length;
                rayhit.ray.dir_y = dy / dir_length;
                rayhit.ray.dir_z = dz / dir_length;
                rayhit.ray.time = 0.0f;
                rayhit.ray.tfar = dir_length;
                rayhit.ray.mask = 0xFFFFFFFFu;
                rayhit.ray.id = 0;
                rayhit.ray.flags = 0;

                if (!std::isfinite(rayhit.ray.org_x) || !std::isfinite(rayhit.ray.org_y) ||
                    !std::isfinite(rayhit.ray.org_z) || !std::isfinite(rayhit.ray.dir_x) ||
                    !std::isfinite(rayhit.ray.dir_y) || !std::isfinite(rayhit.ray.dir_z) ||
                    !(rayhit.ray.tnear >= 0.0f) || !std::isfinite(rayhit.ray.tfar) ||
                    !(rayhit.ray.tfar > rayhit.ray.tnear)) {
                    rayhit.ray.tfar = -1.0f;
                    rayhit.hit.geomID = RTC_INVALID_GEOMETRY_ID;
                    return rayhit;
                }

                if (this->scene != nullptr && this->device != nullptr) {
                    RTCIntersectArguments args;
                    rtcInitIntersectArguments(&args);
                    rtcIntersect1(this->scene, &rayhit, &args);
                }
                return rayhit;
            }
            catch (...) {
                printf( "Raycast error\n");
                return rayhit;
            }
        }

        TriangleMeshData* GetGeomeoryData(uint32_t geomId) {
            std::shared_lock<std::shared_mutex> lock(scene_mutex_);
            if (scene == nullptr || geomId == RTC_INVALID_GEOMETRY_ID) {
                return nullptr;
            }
            RTCGeometry geometry = rtcGetGeometry(scene, geomId);
            return geometry != nullptr ? (TriangleMeshData*)rtcGetGeometryUserData(geometry) : nullptr;
        }



        vector<shared_ptr<TriangleMeshData>> GetNearMesh(FVector Position, double RadiusSquare) const {
            // Debug rendering must neither wait for a BVH commit nor hold raw
            // mesh pointers after the lock is released and a rebuild retires them.
            std::shared_lock<std::shared_mutex> lock(scene_mutex_, std::try_to_lock);
            vector<shared_ptr<TriangleMeshData>> result;
            if (!lock.owns_lock()) return result;

            // UE horizontal plane is X/Y (Z-up). Proximity uses mesh AABB, not
            // actor Transform.p alone — large buildings often have origin far
            // from the visual hull, so origin-only tests missed nearby walls.
            for (const auto& meshData : mesh_datas) {
                if (!meshData || meshData->Vertices.empty()) {
                    continue;
                }
                float min_x = meshData->Vertices[0].x, max_x = min_x;
                float min_y = meshData->Vertices[0].y, max_y = min_y;
                for (const auto& v : meshData->Vertices) {
                    min_x = std::min(min_x, v.x); max_x = std::max(max_x, v.x);
                    min_y = std::min(min_y, v.y); max_y = std::max(max_y, v.y);
                }
                const double cx = 0.5 * (static_cast<double>(min_x) + static_cast<double>(max_x));
                const double cy = 0.5 * (static_cast<double>(min_y) + static_cast<double>(max_y));
                const double hx = 0.5 * (static_cast<double>(max_x) - static_cast<double>(min_x));
                const double hy = 0.5 * (static_cast<double>(max_y) - static_cast<double>(min_y));
                const double dx = std::abs(static_cast<double>(Position.X) - cx) - hx;
                const double dy = std::abs(static_cast<double>(Position.Y) - cy) - hy;
                const double ox = std::max(0.0, dx);
                const double oy = std::max(0.0, dy);
                if ((ox * ox + oy * oy) <= RadiusSquare) {
                    result.push_back(meshData);
                    continue;
                }
                const double ax = static_cast<double>(meshData->Transform.p.x) - Position.X;
                const double ay = static_cast<double>(meshData->Transform.p.y) - Position.Y;
                if ((ax * ax + ay * ay) <= RadiusSquare) {
                    result.push_back(meshData);
                }
            }
            return result;
        }
    private:
        mutable std::shared_mutex scene_mutex_{};
        RTCDevice device;
        RTCScene  scene;
        RTCSceneFlags scene_flags_ = RTC_SCENE_FLAG_DYNAMIC;
        RTCBuildQuality build_quality_ = RTC_BUILD_QUALITY_LOW;
        PhysxSceneLayer layer_ = PhysxSceneLayer::Static;
        std::unordered_map<T, uint32_t, Hash> geometry_id_map = {};
        vector<shared_ptr<TriangleMeshData>> mesh_datas = {};
        KeyExtractor getKey;
    };
} // namespace Physics

Physics::VisibleScene<PrunerPayload, PrunerPayloadHash>* DynamicLoadScene;
Physics::VisibleScene<PrunerPayload, PrunerPayloadHash>* StaticCacheScene;
Physics::DynamicInstanceScene* DynamicRigidScene;
Physics::VisibleScene<uint64_t, Int64Hash>* HeightFieldScene;

inline Physics::VisibleScene<PrunerPayload, PrunerPayloadHash>* GetActiveStaticScene() {
    auto status = PhysxGetCacheStatus();
    if (status.using_cache && StaticCacheScene != nullptr) {
        return StaticCacheScene;
    }
    return DynamicLoadScene;
}

class Throttler {
public:
    Throttler();
    // ZEN updater pattern (sub_461654 / sub_4620FC / sub_462BFC):
    //   do_work();  then  nanosleep(interval);
    // 每个周期都睡满 interval —— ZEN 没有“短重试”分支。
    void executeTaskWithSleep(const std::string& taskName,
                              std::chrono::duration<double> interval,
                              const std::function<void()>& task);
    // 两档版本:任务返回 true 表示"这拍拿到场景了"(几何已抽) → 睡长档;
    // 返回 false = 空转 → 睡短档重试。对应 0x41046185c / 0x410462da8 的 cbz 分支。
    void executeTaskWithSleep(const std::string& taskName,
                              std::chrono::duration<double> steady_interval,
                              std::chrono::duration<double> idle_interval,
                              const std::function<bool()>& task);
private:
    static void InterruptibleSleep(std::chrono::duration<double> total);
};
Throttler::Throttler() {}
void Throttler::InterruptibleSleep(std::chrono::duration<double> total) {
    auto remaining = total;
    while (remaining > std::chrono::duration<double>::zero() && !PhysxShouldStopThreads()) {
        const auto chunk = remaining > std::chrono::duration<double>(0.05)
            ? std::chrono::duration<double>(0.05)
            : remaining;
        std::this_thread::sleep_for(chunk);
        remaining -= chunk;
    }
}
void Throttler::executeTaskWithSleep(const std::string& /*taskName*/,
                                     std::chrono::duration<double> interval,
                                     const std::function<void()>& task)
{
    // Work first (matches ZEN post-work sleep), then sleep.
    task();
    if (PhysxShouldStopThreads()) {
        return;
    }
    if (interval > std::chrono::duration<double>::zero()) {
        InterruptibleSleep(interval);
    }
}
void Throttler::executeTaskWithSleep(const std::string& /*taskName*/,
                                     std::chrono::duration<double> steady_interval,
                                     std::chrono::duration<double> idle_interval,
                                     const std::function<bool()>& task)
{
    const bool had_scene = task();
    if (PhysxShouldStopThreads()) {
        return;
    }
    const auto interval = had_scene ? steady_interval : idle_interval;
    if (interval > std::chrono::duration<double>::zero()) {
        InterruptibleSleep(interval);
    }
}

namespace VisibleCheck {
    inline bool IsLikelyValidPtr(uint64_t ptr) {
        return ptr > 0x10000ull && ptr < 0x7fff00000000ull;
    }

    inline bool HasValidSceneContext() {
        const int pid = GetTargetPid();
        if (pid <= 0) {
            return false;
        }
        const uint64_t physx_ptr = GetPhysxInstancePtr();
        if (!IsLikelyValidPtr(physx_ptr)) {
            return false;
        }
        const uint64_t scene_array = read<uint64_t>(physx_ptr + 0x8);
        if (!IsLikelyValidPtr(scene_array)) {
            return false;
        }
        const uint64_t first_scene = read<uint64_t>(scene_array);
        return IsLikelyValidPtr(first_scene);
    }

    // 按范围更新场景
    void UpdateSceneByRange() {
        PhysxSetBackgroundThreadPriority();
        std::unordered_map<PrunerPayload, physx::PxTransform, PrunerPayloadHash> cache{};
        std::set<PrunerPayload> currentSceneObjects{};
        std::unordered_map<PrunerPayload, uint64_t, PrunerPayloadHash> alwaysCheckShape{};
        uint32_t lastUpdateTimestamp = 0;
        bool had_valid_context = false;
        uint64_t active_map_sig = 0;
        uint32_t active_map_key = 0;
        auto last_map_sig_check = std::chrono::steady_clock::now() - std::chrono::seconds(60);
        Throttler Throttlered;
        while (!PhysxShouldStopThreads()) {
            // IDA SceneRangeUpdater 两档 post-work sleep:有场景 10s / 空转 500ms
            // (0x41046185c cbz → 0x410461b48 #0x1DCD6500 ; 否则 0x4104617dc #0x2540BE400)。
            Throttlered.executeTaskWithSleep("UpdateSceneByRangeSleep",
                                             std::chrono::milliseconds(kZenSceneRangeSteadyMs),
                                             std::chrono::milliseconds(kZenSceneRangeIdleMs),
                                             [&cache, &currentSceneObjects, &lastUpdateTimestamp, &alwaysCheckShape, &had_valid_context, &active_map_sig, &active_map_key, &last_map_sig_check]() -> bool {
                auto& cache_manager = GetStaticCacheManager();
                if (!HasValidSceneContext()) {
                    if (had_valid_context) {
                        had_valid_context = false;
                        cache.clear();
                        currentSceneObjects.clear();
                        alwaysCheckShape.clear();
                        lastUpdateTimestamp = 0;
                        active_map_sig = 0;
                        active_map_key = 0;
                        if (DynamicLoadScene != nullptr) {
                            DynamicLoadScene->ClearAll();
                        }
                        if (StaticCacheScene != nullptr) {
                            StaticCacheScene->ClearAll();
                        }
                        PhysxCacheStatus status = cache_manager.GetStatus();
                        status.map_sig = 0;
                        status.using_cache = false;
                        status.has_cache = false;
                        status.building = false;
                        status.progress = 0.0f;
                        cache_manager.UpdateStatus(status);
                        PhysxImportantLog("[Scene] clear static scenes on invalid context");
                    }
                    return false;  // 无场景 → 短档重试
                }
                had_valid_context = true;

                const auto mode = cache_manager.GetMode();
                if (mode == PhysxCacheMode::Off) {
                    auto status = cache_manager.GetStatus();
                    if (status.using_cache) {
                        status.using_cache = false;
                        status.progress = 0.0f;
                        cache_manager.UpdateStatus(status);
                        if (StaticCacheScene != nullptr) {
                            StaticCacheScene->ClearAll();
                        }
                    }
                }

                const uint32_t current_map_key = PhysxGetCurrentStaticMapKey();
                const auto now = std::chrono::steady_clock::now();
                const bool should_check_sig = (active_map_sig == 0)
                                           || (current_map_key != 0 && current_map_key != active_map_key)
                                           || (now - last_map_sig_check >= std::chrono::seconds(60));
                if (mode != PhysxCacheMode::Off && should_check_sig) {
                    last_map_sig_check = now;
                    const uint64_t current_map_sig = ComputeStaticMapSignature();
                    if ((current_map_key != 0 && current_map_key != active_map_key)
                        || (current_map_sig != 0 && current_map_sig != active_map_sig)) {
                        active_map_sig = current_map_sig;
                        active_map_key = current_map_key;
                        cache.clear();
                        currentSceneObjects.clear();
                        alwaysCheckShape.clear();
                        lastUpdateTimestamp = 0;
                        if (DynamicLoadScene != nullptr) {
                            DynamicLoadScene->ClearAll();
                        }
                        if (StaticCacheScene != nullptr) {
                            StaticCacheScene->ClearAll();
                        }

                        std::vector<TriangleMeshData> cached_meshes{};
                        std::string cache_path{};
                        bool loaded_own_cache =
                            current_map_sig != 0 && LoadStaticCacheFile(current_map_sig, cached_meshes, &cache_path);
                        bool loaded_fallback = false;
                        if (!loaded_own_cache && current_map_key != 0) {
                            loaded_fallback = LoadWbcFallbackMapFile(
                                current_map_key, cached_meshes, &cache_path);
                        }
                        const bool loaded_cache = loaded_own_cache || loaded_fallback;
                        std::string fallback_reason{};
                        if (!loaded_cache) {
                            fallback_reason = current_map_sig != 0
                                ? "PXSC and WBCMAP miss"
                                : "map_sig unavailable and WBCMAP miss";
                        }

                        const bool cache_file_exists =
                            current_map_sig != 0 &&
                            FileExists(cache_manager.BuildPathForSig(current_map_sig));
                        PhysxCacheStatus status = cache_manager.GetStatus();
                        if (loaded_cache) {
                            status.map_sig = current_map_sig;
                            status.has_cache = true;
                            status.using_cache = true;
                            if (!status.building) status.progress = 1.0f;
                            cache_manager.UpdateStatus(status);
                        } else {
                            // Missing/corrupt local models must immediately
                            // select the live DynamicRigid + HeightField +
                            // range-extracted static path. Never leave stale
                            // `using_cache` state from the previous map.
                            cache_manager.MarkLiveFallback(current_map_sig,
                                                           mode != PhysxCacheMode::Off &&
                                                           cache_file_exists);
                        }

                        if (loaded_cache && StaticCacheScene != nullptr) {
                            StaticCacheScene->UpdateMesh(std::move(cached_meshes), {});
                            PhysxImportantLog("[Cache] hit source=%s map_sig=0x%llx map_key=%u path=%s mesh=%zu",
                                              loaded_own_cache ? "own-pxsc" : "fallback-wbcmap",
                                              static_cast<unsigned long long>(current_map_sig),
                                              current_map_key,
                                              cache_path.c_str(),
                                              cached_meshes.size());
                        } else if (mode == PhysxCacheMode::ReadWrite && current_map_sig != 0) {
                            const auto build_status = cache_manager.GetStatus();
                            if (!build_status.building) {
                                PhysxJoinStaticCacheBuildThread();
                            }
                            if (!build_status.building && cache_manager.TryBeginBuild(current_map_sig)) {
                                PhysxImportantLog("[Cache] miss map_sig=0x%llx, start build",
                                                  static_cast<unsigned long long>(current_map_sig));
                                const bool started = PhysxStartStaticCacheBuildThread(std::thread([current_map_sig]() {
                                    auto& manager = GetStaticCacheManager();
                                    manager.SetProgress(0.1f);
                                    uint32_t promoted = 0;
                                    std::vector<TriangleMeshData> meshes = CollectStaticCacheMeshes(&promoted);
                                    if (PhysxShouldStopThreads()) {
                                        manager.FinishBuild(false, false, false);
                                        return;
                                    }
                                    manager.SetProgress(0.72f);

                                    std::string out_path{};
                                    const bool saved = !meshes.empty() && SaveStaticCacheFile(current_map_sig, meshes, &out_path);
                                    bool using_cache_now = false;

                                    const auto status_now = manager.GetStatus();
                                    if (!PhysxShouldStopThreads() && saved && status_now.map_sig == current_map_sig && StaticCacheScene != nullptr) {
                                        std::vector<TriangleMeshData> loaded{};
                                        if (LoadStaticCacheFile(current_map_sig, loaded, nullptr)) {
                                            StaticCacheScene->ClearAll();
                                            StaticCacheScene->UpdateMesh(std::move(loaded), {});
                                            using_cache_now = true;
                                        }
                                    }
                                    manager.FinishBuild(saved, saved, using_cache_now);
                                    PhysxImportantLog("[Cache] build_done sig=0x%llx saved=%d using_cache=%d meshes=%zu promoted=%u path=%s",
                                                      static_cast<unsigned long long>(current_map_sig),
                                                      saved ? 1 : 0,
                                                      using_cache_now ? 1 : 0,
                                                      meshes.size(),
                                                      promoted,
                                                      out_path.c_str());
                                }));
                                if (!started) {
                                    cache_manager.FinishBuild(false, false, false);
                                }
                            }
                        } else if (!fallback_reason.empty()) {
                            PhysxImportantLog("[Cache] fallback map_sig=0x%llx reason=%s",
                                              static_cast<unsigned long long>(current_map_sig),
                                              fallback_reason.c_str());
                        }
                    }
                }

                const auto status = cache_manager.GetStatus();
                if (status.using_cache && mode != PhysxCacheMode::Off) {
                    return true;  // 已有静态缓存供 LOS,无需重扫 → 长档
                }

                std::set<PrunerPayload> willRemoveObjects{};
                auto Meshs = LoadShapeByRange(lastUpdateTimestamp, cache, currentSceneObjects, willRemoveObjects, alwaysCheckShape);
                if ((!Meshs.empty() || !willRemoveObjects.empty()) && DynamicLoadScene != nullptr) {
                    DynamicLoadScene->UpdateMesh(std::move(Meshs), willRemoveObjects);
                }
                // BVH 里已有静态几何 = 场景抽到了 → 长档;空 = 还没抽到 → 短档重试。
                return !currentSceneObjects.empty();
            });
        }
    }

    void UpdateDynamicHeightField() {
        PhysxSetBackgroundThreadPriority();
        std::set<PrunerPayload> UniqueSet{};
        std::set<PrunerPayload> HeightFieldSet{};
        std::set<uint64_t> HeightFieldSamplePtrSet{};
        uint32_t lastUpdateTimestamp = 0;
        bool had_valid_context = false;
        Throttler Throttlered;
        while (!PhysxShouldStopThreads()) {
            // IDA HeightFieldUpdater 两档 post-work sleep:有场景 15s / 空转 1s
            // (0x410462da8 cbz → 0x410463060 #0x3B9ACA00 ; 否则 0x410462d20 #0x37E11D600)。
            Throttlered.executeTaskWithSleep("HeightFieldUpdateSleep",
                                             std::chrono::milliseconds(kZenHeightFieldSteadyMs),
                                             std::chrono::milliseconds(kZenHeightFieldIdleMs),
                                             [&UniqueSet, &HeightFieldSet, &HeightFieldSamplePtrSet, &lastUpdateTimestamp, &had_valid_context]() -> bool {
                if (!HasValidSceneContext()) {
                    if (had_valid_context) {
                        had_valid_context = false;
                        UniqueSet.clear();
                        HeightFieldSet.clear();
                        HeightFieldSamplePtrSet.clear();
                        lastUpdateTimestamp = 0;
                        if (HeightFieldScene != nullptr) {
                            HeightFieldScene->ClearAll();
                        }
                        LOGI("[PhysX][Scene] clear HeightFieldScene on invalid context");
                    }
                    return false;  // 无场景 → 短档重试
                }
                had_valid_context = true;
                std::set<uint64_t> RemoveHeightFieldKey{};
                auto Meshs = RefreshDynamicLoadHeightField(lastUpdateTimestamp, UniqueSet, HeightFieldSet, HeightFieldSamplePtrSet, RemoveHeightFieldKey);
                if (!Meshs.empty() || !RemoveHeightFieldKey.empty()) HeightFieldScene->UpdateMesh(std::move(Meshs), RemoveHeightFieldKey);
                return !UniqueSet.empty();
            });
        }
    }

    void UpdateDynamicRigid() {
        PhysxSetBackgroundThreadPriority();
        Physics::DynamicRigidScanner scanner;
        uint64_t last_success = Physics::DynamicNowMs();
        uint64_t last_diag = last_success;
        auto previous_reads=PhysxThreadReadMetrics;
        unsigned long long tick_us=0,cpu_us=0,ticks=0;
        DynamicRigidUpdateStats totals{};
        while (!PhysxShouldStopThreads()) {
            const uint64_t wake = PhysxDynamicWakeGeneration.load(std::memory_order_acquire);
            DynamicRigidUpdateStats stats{};
            const bool diagnostics = PhysxDiagnosticsEnabled();
            const auto started = diagnostics ? std::chrono::steady_clock::now()
                                             : std::chrono::steady_clock::time_point{};
            const auto cpu_started = diagnostics ? PhysxThreadCpuUs() : 0;
            const bool valid = DynamicRigidScene && scanner.Tick(*DynamicRigidScene,stats);
            const uint64_t now = Physics::DynamicNowMs();
            if (valid) last_success=now;
            else if (now-last_success>500) {
                scanner.Reset();
                if (DynamicRigidScene) DynamicRigidScene->ClearAll();
                last_success=now;
            }
            if (diagnostics) {
                tick_us+=std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now()-started).count();
                cpu_us+=PhysxThreadCpuUs()-cpu_started;++ticks;
                totals.candidates=stats.candidates;totals.retained=stats.retained;
                totals.added+=stats.added;totals.removed+=stats.removed;
                totals.mesh_rebuilds+=stats.mesh_rebuilds;totals.transform_updates+=stats.transform_updates;
                totals.rejected_filter+=stats.rejected_filter;totals.rejected_geometry+=stats.rejected_geometry;
                totals.rejected_bounds+=stats.rejected_bounds;totals.rejected_distance+=stats.rejected_distance;
                totals.read_failures+=stats.read_failures;totals.cache_hits+=stats.cache_hits;
            }
            if (now-last_diag>=1000) {
                const auto reads=PhysxThreadReadMetrics;
                if (diagnostics) {
                    PhysxImportantLog("[PhysX][Dynamic] candidates=%u retained=%u filter=%u geometry=%u bounds=%u distance=%u "
                         "read_failures=%u added=%u removed=%u rebuild=%u transform=%u mesh_hits=%u "
                         "backend_calls=%llu requested_bytes=%llu backend_failures=%llu "
                         "ticks=%llu tick_us=%llu cpu_us=%llu commit_us=%llu",
                         totals.candidates,totals.retained,totals.rejected_filter,totals.rejected_geometry,
                         totals.rejected_bounds,totals.rejected_distance,totals.read_failures,totals.added,
                         totals.removed,totals.mesh_rebuilds,totals.transform_updates,totals.cache_hits,
                         reads.calls-previous_reads.calls,reads.requested_bytes-previous_reads.requested_bytes,
                         reads.failures-previous_reads.failures,ticks,tick_us,cpu_us,
                         static_cast<unsigned long long>(DynamicRigidScene->CommitUs()));
                }
                previous_reads=reads;totals={};last_diag=now;tick_us=cpu_us=ticks=0;
            }
            // Adaptive membership scans are inside Tick; fast pose + timestamp
            // polling remains <=50ms even after a long idle period.
            std::unique_lock<std::mutex> lock(PhysxDynamicWakeMutex);
            PhysxDynamicWakeCondition.wait_for(lock,std::chrono::milliseconds(
                px_dynamic_policy::PoseInterval(PhysxGetRefreshIntervalMs())),[wake] {
                return PhysxShouldStopThreads() ||
                    PhysxDynamicWakeGeneration.load(std::memory_order_acquire)!=wake;
            });
        }
    }

}


// namespace LineTrace 已删: LineTraceSingle / getNextHint 全仓零调用者
// (只有 esp_projection.cpp 里一句 IDA 地址注释提到名字)。它与
// TraceBlockingScene 功能重复,且内部会调 GetGeomeoryData 再取一次
// scene_mutex_ —— 留着就是一份照抄我的多持锁模板。

#endif // PX_BVH_H
