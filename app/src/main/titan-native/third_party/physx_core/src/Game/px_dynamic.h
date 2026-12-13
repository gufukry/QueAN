#pragma once
// Include via PhysX.h. Only the updater mutates slots/cache; queries retain an
// immutable committed snapshot. Never update an Embree scene in use by readers.
#include "rtcore.h"
#include "px_dynamic_policy.h"

namespace Physics {
inline bool DynamicPtr(uint64_t p) { return p > 0x10000 && p < 0x7fff00000000ull; }
inline uint64_t DynamicNowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline bool DynamicRead(uint64_t p, void* out, size_t bytes) {
    return DynamicPtr(p) && physx_driver_read_memory(GetTargetPid(), p, out, bytes) == 1;
}
// Return per-item success. An unreadable member is not a zero-pose or deletion.
inline std::vector<uint8_t> DynamicBatch(std::vector<PhysxDriverBatchReadOp>& ops) {
    std::vector<uint8_t> ok(ops.size(), 0);
    if (ops.empty()) return ok;
    if (physx_driver_batch_read(GetTargetPid(), ops.data(), ops.size()) == 1) {
        for (size_t i = 0; i < ops.size(); ++i) ok[i] = ops[i].result == 0;
    } else {
        for (size_t i = 0; i < ops.size(); ++i)
            ok[i] = DynamicRead(ops[i].remote_va,
                reinterpret_cast<void*>(ops[i].local_va), ops[i].size);
    }
    return ok;
}
inline void DynamicReadOp(std::vector<PhysxDriverBatchReadOp>& ops,
                          uint64_t address, void* out, size_t bytes) {
    ops.push_back({address, reinterpret_cast<uintptr_t>(out), bytes, -1});
}
template<class T> inline void DynamicKeyAppend(std::string& key, const T& value) {
    key.append(reinterpret_cast<const char*>(&value), sizeof(value));
}
inline bool DynamicPoseChanged(const physx::PxTransform& a, const physx::PxTransform& b) {
    const auto d = a.p-b.p;
    const float dot = std::fabs(a.q.x*b.q.x + a.q.y*b.q.y + a.q.z*b.q.z + a.q.w*b.q.w);
    return d.magnitudeSquared() > .01f || dot < .99999f;
}

struct DynamicLocalMesh {
    // Declaration order matters: scene is released in destructor while its
    // shared vertex/index buffers are still alive (including SIMD padding).
    TriangleMeshData data;
    RTCScene scene = nullptr;
    size_t vertex_count = 0;
    float bound_radius = 0;
    ~DynamicLocalMesh() { if (scene) rtcReleaseScene(scene); }
    size_t Bytes() const { return data.Vertices.capacity()*sizeof(physx::PxVec3) +
                                data.Indices.capacity()*sizeof(uint32_t); }
};
struct DynamicInstance {
    std::shared_ptr<DynamicLocalMesh> mesh;
    physx::PxTransform pose{physx::PxIdentity};
    uint8_t flags = 0;
    FilterDataT query{}, simulation{};
};
using DynamicInstances = std::unordered_map<PrunerPayload, DynamicInstance, PrunerPayloadHash>;

class DynamicInstanceScene {
    struct Slot {
        RTCScene scene = nullptr;
        DynamicInstances instances;
        std::unordered_map<PrunerPayload, unsigned, PrunerPayloadHash> ids;
        uint64_t generation = 0;
        explicit Slot(RTCDevice device) {
            scene = rtcNewScene(device);
            rtcSetSceneFlags(scene, RTC_SCENE_FLAG_DYNAMIC);
            rtcSetSceneBuildQuality(scene, RTC_BUILD_QUALITY_LOW);
            rtcCommitScene(scene);
        }
        ~Slot() { if (scene) rtcReleaseScene(scene); }
    };
    RTCDevice device_ = nullptr;
    std::array<std::shared_ptr<Slot>, 3> slots_{};
    std::shared_ptr<Slot> foreground_;
    uint64_t generation_ = 0; // producer only; exposed generation is in snapshot
    std::atomic<uint64_t> commit_us_{0};
public:
    DynamicInstanceScene() {
        device_ = rtcNewDevice("threads=1");
        for (auto& slot : slots_) slot = std::make_shared<Slot>(device_);
        std::atomic_store(&foreground_, slots_[0]);
    }
    ~DynamicInstanceScene() {
        std::atomic_store(&foreground_, std::shared_ptr<Slot>{});
        for (auto& slot : slots_) slot.reset();
        if (device_) rtcReleaseDevice(device_);
    }
    uint64_t Generation() const {
        const auto view = std::atomic_load(&foreground_);
        return view ? view->generation : 0;
    }
    uint64_t CommitUs() const { return commit_us_.load(std::memory_order_relaxed); }
    std::shared_ptr<DynamicLocalMesh> BuildLocal(TriangleMeshData&& data) {
        if (data.Vertices.empty() || data.Indices.empty() || data.Indices.size()%3) return {};
        physx::PxVec3 lo=data.Vertices[0], hi=lo;
        float radius_sq = 0;
        for (const auto& v : data.Vertices) {
            if (!v.isFinite()) return {};
            lo.x=std::min(lo.x,v.x); lo.y=std::min(lo.y,v.y); lo.z=std::min(lo.z,v.z);
            hi.x=std::max(hi.x,v.x); hi.y=std::max(hi.y,v.y); hi.z=std::max(hi.z,v.z);
            radius_sq=std::max(radius_sq,v.magnitudeSquared());
        }
        if (!px_dynamic_policy::ValidBounds(hi.x-lo.x,hi.y-lo.y,hi.z-lo.z) ||
            radius_sq > 400000000.f) return {};
        for (auto i : data.Indices) if (i >= data.Vertices.size()) return {};
        auto local=std::make_shared<DynamicLocalMesh>();
        local->vertex_count=data.Vertices.size();
        local->bound_radius=std::sqrt(radius_sq);
        data.Vertices.push_back(data.Vertices.back()); // FLOAT3 SIMD tail padding
        local->data=std::move(data);
        local->scene=rtcNewScene(device_);
        rtcSetSceneBuildQuality(local->scene,RTC_BUILD_QUALITY_MEDIUM);
        RTCGeometry geom=rtcNewGeometry(device_,RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetSharedGeometryBuffer(geom,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,
            local->data.Vertices.data(),0,sizeof(physx::PxVec3),local->vertex_count);
        rtcSetSharedGeometryBuffer(geom,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,
            local->data.Indices.data(),0,3*sizeof(uint32_t),local->data.Indices.size()/3);
        rtcCommitGeometry(geom);
        rtcAttachGeometry(local->scene,geom);
        rtcReleaseGeometry(geom);
        rtcCommitScene(local->scene);
        if (rtcGetDeviceError(device_) != RTC_ERROR_NONE) return {};
        return local;
    }
    // Publish only after successful commit. If the two retired slots still have
    // readers, defer rather than block LOS or allocate an unbounded scene queue.
    bool Publish(const DynamicInstances& desired) {
        const auto front=std::atomic_load(&foreground_);
        std::shared_ptr<Slot> back;
        for (const auto& slot : slots_)
            if (slot != front && slot.use_count()==1) { back=slot; break; }
        if (!back) return false;
        const auto started=std::chrono::steady_clock::now();
        for (auto it=back->ids.begin(); it!=back->ids.end();) {
            const auto desired_it=desired.find(it->first);
            if (desired_it==desired.end() ||
                back->instances.at(it->first).mesh != desired_it->second.mesh) {
                rtcDetachGeometry(back->scene,it->second);
                back->instances.erase(it->first);
                it=back->ids.erase(it);
            } else ++it;
        }
        for (const auto& pair : desired) {
            const auto& key=pair.first; const auto& instance=pair.second;
            auto old=back->instances.find(key);
            const bool changed=old==back->instances.end() || DynamicPoseChanged(old->second.pose,instance.pose);
            if (!changed) continue; // Keep the pose actually committed to this slot.
            RTCGeometry geom;
            const bool add=old==back->instances.end();
            if (add) {
                geom=rtcNewGeometry(device_,RTC_GEOMETRY_TYPE_INSTANCE);
                rtcSetGeometryInstancedScene(geom,instance.mesh->scene);
            } else geom=rtcGetGeometry(back->scene,back->ids.at(key));
            const PhysX::PxMatrix3x3T r(physx::PxVec4(instance.pose.q.x,instance.pose.q.y,
                                                   instance.pose.q.z,instance.pose.q.w));
            const float matrix[16]={r.column0.x,r.column0.y,r.column0.z,0,
                r.column1.x,r.column1.y,r.column1.z,0,r.column2.x,r.column2.y,r.column2.z,0,
                instance.pose.p.x,instance.pose.p.y,instance.pose.p.z,1};
            rtcSetGeometryTransform(geom,0,RTC_FORMAT_FLOAT4X4_COLUMN_MAJOR,matrix);
            rtcCommitGeometry(geom);
            if (add) { back->ids[key]=rtcAttachGeometry(back->scene,geom); rtcReleaseGeometry(geom); }
            back->instances[key]=instance;
        }
        rtcCommitScene(back->scene);
        commit_us_.store(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now()-started).count(),std::memory_order_relaxed);
        if (rtcGetDeviceError(device_) != RTC_ERROR_NONE) {
            // Retire the failed slot, keeping the last complete foreground.
            for (auto& slot:slots_) if (slot==back) slot=std::make_shared<Slot>(device_);
            return false;
        }
        back->generation=++generation_;
        std::atomic_store(&foreground_,back);
        PhysxBumpLayerGeneration(PhysxSceneLayer::DynamicRigid);
        return true;
    }
    bool ClearAll() {
        auto front=std::atomic_load(&foreground_);
        return front->instances.empty() || Publish({});
    }
    RTCRayHit Raycast(physx::PxVec3& origin, physx::PxVec3& target,
                      float tnear=0.f, bool* available=nullptr, uint64_t* generation=nullptr) const {
        const auto view=std::atomic_load(&foreground_);
        RTCRayHit hit{}; hit.hit.geomID=hit.hit.primID=RTC_INVALID_GEOMETRY_ID;
        for (auto& id:hit.hit.instID) id=RTC_INVALID_GEOMETRY_ID;
        if (available) *available=bool(view);
        if (generation) *generation=view ? view->generation : 0;
        const auto delta=target-origin; const float length=delta.magnitude();
        if (!view || !origin.isFinite() || !target.isFinite() || !(length>0)) return hit;
        hit.ray.org_x=origin.x; hit.ray.org_y=origin.y; hit.ray.org_z=origin.z;
        hit.ray.dir_x=delta.x/length; hit.ray.dir_y=delta.y/length; hit.ray.dir_z=delta.z/length;
        hit.ray.tnear=std::max(0.f,tnear); hit.ray.tfar=length; hit.ray.mask=0xffffffff;
        RTCIntersectArguments args; rtcInitIntersectArguments(&args);
        rtcIntersect1(view->scene,&hit,&args);
        return hit;
    }
    // Debug rendering alone materializes world vertices; LOS uses instances.
    std::vector<std::shared_ptr<TriangleMeshData>> GetNearMesh(FVector center,double radius_sq) const {
        const auto view=std::atomic_load(&foreground_);
        std::vector<std::shared_ptr<TriangleMeshData>> result;
        if (!view) return result;
        for (const auto& pair:view->instances) {
            const auto& inst=pair.second;
            const float dx=inst.pose.p.x-center.X,dy=inst.pose.p.y-center.Y;
            if (std::sqrt(dx*dx+dy*dy)>std::sqrt(radius_sq)+inst.mesh->bound_radius) continue;
            auto mesh=std::make_shared<TriangleMeshData>(inst.mesh->data);
            mesh->Vertices.resize(inst.mesh->vertex_count);
            for (auto& v:mesh->Vertices) v=inst.pose.transform(v);
            mesh->UniqueKey1=pair.first; mesh->Transform=inst.pose;
            result.push_back(std::move(mesh));
        }
        return result;
    }
};

class DynamicRigidScanner {
    struct Record {
        PhysX::ShapeT shape{};
        std::string geometry_key;
        uint64_t shape_fail_since=0, pose_fail_since=0, retry_at=0;
    };
    std::unordered_map<PrunerPayload,Record,PrunerPayloadHash> records_;
    std::unordered_map<std::string,std::shared_ptr<DynamicLocalMesh>> meshes_;
    std::unordered_map<uint64_t,PhysX::TriangleMeshT> triangle_headers_;
    std::unordered_map<uint64_t,PhysX::ConvexMeshT> convex_headers_;
    DynamicInstances desired_;
    std::vector<uint64_t> scenes_;
    std::vector<uint32_t> timestamps_;
    std::unordered_map<uint64_t,uint64_t> actor_fail_since_;
    // Tick/Collect 每拍(33–50ms,nice-19 线程)原来按局部变量重建的临时容器,改为成员复用
    // 容量:每次使用前 clear/assign,读取集合、批读内容与 Publish 结果逐位不变,只去掉与
    // render/reader 线程共享 allocator 的争用(scanner 本身是 UpdateDynamicRigid 的持久对象)。
    std::vector<uint64_t> tick_scenes_;
    std::vector<uint32_t> tick_stamps_;
    std::vector<PrunerPayload> tick_objects_;
    std::unordered_set<PrunerPayload,PrunerPayloadHash> tick_members_;
    std::vector<PhysX::ShapeT> tick_shapes_;
    std::vector<uint64_t> tick_actors_;
    std::vector<PhysX::BodyCoreT> tick_bodies_;
    std::vector<PhysxDriverBatchReadOp> tick_ops_;
    std::unordered_map<uint64_t,size_t> tick_lookup_;
    std::vector<uint64_t> collect_ptrs_;
    std::vector<PhysxActorScanView> collect_views_;
    std::vector<PhysxDriverBatchReadOp> collect_ops_;
    std::vector<uint64_t> collect_shapes_;
    uint32_t map_=0;
    uint64_t next_membership_=0,last_change_=0,last_wake_=0;
    bool pending_=false;

    bool ReadScenes(std::vector<uint64_t>& scenes,std::vector<uint32_t>& stamps) {
        TArray<uint64_t> array{};
        if (!DynamicRead(GetPhysxInstancePtr()+8,&array,sizeof(array)) ||
            array.count<0 || array.count>32 || array.max<array.count) return false;
        scenes.resize(array.count);
        if (!scenes.empty() && !DynamicRead(array.base,scenes.data(),scenes.size()*8)) return false;
        stamps.assign(scenes.size()*2,0);
        auto& ops=tick_ops_; ops.clear();   // Tick 在自己用 tick_ops_ 前会再 clear。
        for (size_t i=0;i<scenes.size();++i) {
            if (!DynamicPtr(scenes[i])) return false;
            for (size_t j=0;j<2;++j) DynamicReadOp(ops,scenes[i]+kNpSceneTimestamp0Offset+
                j*sizeof(PhysX::PrunerExtT),&stamps[i*2+j],sizeof(uint32_t));
        }
        const auto ok=DynamicBatch(ops);
        return std::all_of(ok.begin(),ok.end(),[](uint8_t v){return v!=0;});
    }
    bool Collect(const std::vector<uint64_t>& scenes,std::vector<PrunerPayload>& objects) {
        for (auto scene:scenes) {
            TArray<uint64_t> actors{};
            if (!DynamicRead(scene+RigidActors,&actors,sizeof(actors)) || actors.count<0 ||
                actors.count>100000 || actors.max<actors.count) return false;
            auto& ptrs=collect_ptrs_; ptrs.assign(actors.count,0);
            if (!ptrs.empty() && !DynamicRead(actors.base,ptrs.data(),ptrs.size()*8)) return false;
            auto& views=collect_views_; views.assign(ptrs.size(),PhysxActorScanView{});
            auto& ops=collect_ops_; ops.clear();
            for (size_t i=0;i<ptrs.size();++i) DynamicReadOp(ops,ptrs[i],&views[i],sizeof(views[i]));
            const auto ok=DynamicBatch(ops);
            for (size_t i=0;i<ptrs.size();++i) {
                if (!ok[i]) { // Bounded grace for a temporarily unreadable actor.
                    auto [failure, inserted]=actor_fail_since_.emplace(ptrs[i],DynamicNowMs());
                    if (DynamicNowMs()-failure->second < 500)
                        for (const auto& p:records_) if (p.first.Actor==ptrs[i]) objects.push_back(p.first);
                    continue;
                }
                actor_fail_since_.erase(ptrs[i]);
                if (views[i].actor_type!=6 || !views[i].shape_count) continue;
                if (views[i].shape_count>256 || !DynamicPtr(views[i].shape_ptr)) return false;
                if (views[i].shape_count==1) objects.push_back({views[i].shape_ptr,ptrs[i]});
                else {
                    auto& shapes=collect_shapes_; shapes.assign(views[i].shape_count,0);
                    if (!DynamicRead(views[i].shape_ptr,shapes.data(),shapes.size()*8)) return false;
                    for (auto shape:shapes) if (DynamicPtr(shape)) objects.push_back({shape,ptrs[i]});
                }
                if (objects.size()>32768) return false;
            }
        }
        for (auto it=actor_fail_since_.begin();it!=actor_fail_since_.end();) {
            if (DynamicNowMs()-it->second >= 1000) it=actor_fail_since_.erase(it); else ++it;
        }
        std::sort(objects.begin(),objects.end());
        objects.erase(std::unique(objects.begin(),objects.end()),objects.end());
        return true;
    }
    bool BasicFilter(const PhysX::ShapeT& shape) const {
        const auto& core=shape.ShapeCore;
        return IsOccluderGeometryType(core.getGeometryType()) &&
            px_dynamic_policy::BlocksSight(core.mCore.mShapeFlags,core.QueryFilterData.word1,
                px_filter::GetCollisionChannel(core.QueryFilterData.word3)) &&
            px_filter::GetCollisionChannel(core.SimulationFilterData.word3)!=px_filter::ECC_Pawn;
    }
    bool GeometryKey(const PhysX::ShapeT& shape,std::string& key) {
        const auto type=shape.ShapeCore.getGeometryType();
        DynamicKeyAppend(key,type);
        if (type==PxGeometryType::eBOX) {
            const auto& g=(const PhysX::PxBoxGeometry&)shape.GetGeometry();
            if (!px_dynamic_policy::ValidBounds(g.mHalfExtents.x*2,g.mHalfExtents.y*2,g.mHalfExtents.z*2)) return false;
            DynamicKeyAppend(key,g.mHalfExtents);
        } else if (type==PxGeometryType::eTRIANGLEMESH) {
            const auto& g=(const PhysX::PxTriangleMeshGeometryT&)shape.GetGeometry();
            PhysX::TriangleMeshT header{};
            const auto mesh_ptr=(uint64_t)g.mTriangleMesh;
            auto resource=triangle_headers_.find(mesh_ptr);
            if (resource==triangle_headers_.end()) {
                if (!DynamicRead(mesh_ptr,&header,sizeof(header))) return false;
                triangle_headers_.emplace(mesh_ptr,header);
            } else header=resource->second;
            if (
                !DynamicPtr((uint64_t)header.Vertices) || !DynamicPtr((uint64_t)header.mTriangles) ||
                !header.mNbVertices || !header.mNbTriangles || header.mNbVertices>100000 ||
                header.mNbTriangles>200000 || !g.Scale.scale.isFinite()) return false;
            if (IsZenDynamicRigidTrimeshBlacklisted(header.mNbVertices,
                ZenExpandedIndexBytes(header.mNbTriangles),shape.ShapeCore.mCore.mShapeFlags)) return false;
            DynamicKeyAppend(key,g.mTriangleMesh); DynamicKeyAppend(key,g.Scale);
            DynamicKeyAppend(key,header.Vertices); DynamicKeyAppend(key,header.mTriangles);
            DynamicKeyAppend(key,header.mNbVertices); DynamicKeyAppend(key,header.mNbTriangles);
            DynamicKeyAppend(key,header.Flags); DynamicKeyAppend(key,header.mAABB);
        } else if (type==PxGeometryType::eCONVEXMESH) {
            const auto& g=(const PhysX::PxConvexMeshGeometryT&)shape.GetGeometry();
            PhysX::ConvexMeshT header{};
            const auto mesh_ptr=(uint64_t)g.ConvexMesh;
            auto resource=convex_headers_.find(mesh_ptr);
            if (resource==convex_headers_.end()) {
                if (!DynamicRead(mesh_ptr,&header,sizeof(header))) return false;
                convex_headers_.emplace(mesh_ptr,header);
            } else header=resource->second;
            if (
                !DynamicPtr((uint64_t)header.HullData.mPolygons) ||
                !header.HullData.PolygonsNb || header.HullData.HullVerticesNb<3 ||
                !g.Scale.scale.isFinite()) return false;
            DynamicKeyAppend(key,g.ConvexMesh); DynamicKeyAppend(key,g.Scale);
            DynamicKeyAppend(key,header.HullData);
        } else return false;
        return true;
    }
    void Evict() {
        for (auto it=meshes_.begin();it!=meshes_.end();) {
            if (it->second.use_count()==1) it=meshes_.erase(it); else ++it;
        }
    }
public:
    void Reset() {
        records_.clear();desired_.clear();meshes_.clear();scenes_.clear();timestamps_.clear();
        actor_fail_since_.clear();
        next_membership_=0;pending_=true;
    }
    bool Tick(DynamicInstanceScene& scene,DynamicRigidUpdateStats& stats) {
        triangle_headers_.clear();convex_headers_.clear();
        const auto now=DynamicNowMs();
        const uint32_t map=PhysxGetCurrentStaticMapKey();
        if (map!=map_) {Reset(); map_=map; if (!scene.ClearAll()) pending_=true;}
        auto& scenes=tick_scenes_; scenes.clear();
        auto& stamps=tick_stamps_; stamps.clear();
        if (!ReadScenes(scenes,stamps)) { ++stats.read_failures; return false; }
        if (!scenes_.empty() && scenes!=scenes_) { Reset(); scene.ClearAll(); }
        const uint64_t wake=PhysxDynamicWakeGeneration.load(std::memory_order_acquire);
        const bool membership=next_membership_==0 || now>=next_membership_ ||
            scenes!=scenes_ || stamps!=timestamps_ || wake!=last_wake_;
        stats.full_scan=membership;
        if (membership) {
            auto& objects=tick_objects_; objects.clear();
            if (!Collect(scenes,objects)) {++stats.read_failures;return false;}
            stats.candidates=objects.size();
            auto& members=tick_members_; members.clear(); members.insert(objects.begin(),objects.end());
            for (auto it=records_.begin();it!=records_.end();) {
                if (!members.count(it->first)) {
                    const auto removed=desired_.erase(it->first);
                    stats.removed+=removed;pending_|=removed!=0;it=records_.erase(it);
                } else ++it;
            }
            auto& shapes=tick_shapes_; shapes.assign(objects.size(),PhysX::ShapeT{});
            auto& ops=tick_ops_; ops.clear();
            for (size_t i=0;i<objects.size();++i) DynamicReadOp(ops,objects[i].Shape,&shapes[i],sizeof(shapes[i]));
            const auto ok=DynamicBatch(ops);
            for (size_t i=0;i<objects.size();++i) {
                const auto key=objects[i];
                if (!ok[i]) {
                    ++stats.read_failures;
                    auto it=records_.find(key);
                    if (it!=records_.end() && !it->second.shape_fail_since) it->second.shape_fail_since=now;
                    continue;
                }
                if (!BasicFilter(shapes[i])) {
                    ++stats.rejected_filter;
                    const auto removed=desired_.erase(key);
                    stats.removed+=removed;pending_|=removed!=0;records_.erase(key);continue;
                }
                records_[key].shape=shapes[i];
                records_[key].shape_fail_since=0;
                records_[key].retry_at=0; // Failed mesh reads retry only at membership cadence.
            }
            scenes_=scenes;timestamps_=stamps;last_wake_=wake;
        }
        stats.candidates=std::max(stats.candidates,(uint32_t)records_.size());
        // Read just BodyCore, once per actor. Rejected characters/projectiles do
        // not participate in fast pose polling or read full mesh buffers.
        auto& actors=tick_actors_; actors.clear();
        for (const auto& pair:records_) actors.push_back(pair.first.Actor);
        std::sort(actors.begin(),actors.end());actors.erase(std::unique(actors.begin(),actors.end()),actors.end());
        auto& bodies=tick_bodies_; bodies.assign(actors.size(),PhysX::BodyCoreT{});
        auto& ops=tick_ops_; ops.clear();
        for (size_t i=0;i<actors.size();++i) DynamicReadOp(ops,actors[i]+offsetof(PhysX::BodyT,mRigid),&bodies[i],sizeof(bodies[i]));
        const auto ok=DynamicBatch(ops);
        auto& lookup=tick_lookup_; lookup.clear();
        for (size_t i=0;i<actors.size();++i) lookup.emplace(actors[i],i);
        const auto interest=PhysxGetDynamicInterest();
        for (auto& pair:records_) {
            const auto key=pair.first; auto& record=pair.second;
            const auto remove=[&] {
                const auto removed=desired_.erase(key);
                stats.removed+=removed;pending_|=removed!=0;
            };
            if (record.shape_fail_since && now-record.shape_fail_since>=500) {remove();continue;}
            const auto i=lookup.at(key.Actor);
            if (!ok[i]) {
                ++stats.read_failures;
                if (!record.pose_fail_since) record.pose_fail_since=now;
                if (now-record.pose_fail_since>=500) remove();
                continue;
            }
            auto pose=bodies[i].mCore.mBodyToWorld*bodies[i].mBodyToActor.getInverse()*record.shape.ShapeCore.mCore.transform;
            // Small arithmetic/remote-sampling quaternion drift must not make
            // valid moving walls disappear. Normalize within a bounded envelope.
            const float qlen_sq=pose.q.magnitudeSquared();
            if (!ValidateTransform(pose) || qlen_sq<.9f || qlen_sq>1.1f) {++stats.rejected_geometry;remove();continue;}
            pose.q=pose.q.getNormalized();
            record.pose_fail_since=0;
            if (now<record.retry_at) continue;
            const auto old=desired_.find(key);
            const bool had_old=old!=desired_.end();
            const bool refresh_geometry_key=membership || record.geometry_key.empty();
            std::string refreshed_geometry_key;
            if (refresh_geometry_key) {
                if (!GeometryKey(record.shape,refreshed_geometry_key)) {
                    ++stats.rejected_geometry;remove();record.geometry_key.clear();record.retry_at=now+250;continue;
                }
            }
            const std::string& geometry_key=refresh_geometry_key ? refreshed_geometry_key : record.geometry_key;
            auto cached=meshes_.find(geometry_key);
            const float dx=pose.p.x-interest.x,dy=pose.p.y-interest.y,dz=pose.p.z-interest.z;
            const float bound=cached==meshes_.end()?20000.f:cached->second->bound_radius;
            if (!px_dynamic_policy::InsideRadius(std::sqrt(dx*dx+dy*dy+dz*dz),bound,interest.radius,had_old)) {
                ++stats.rejected_distance;remove();continue;
            }
            if (cached==meshes_.end()) {
                // Bound memory growth across destroyed objects/address reuse.
                Evict();
                size_t bytes=0;for (const auto& p:meshes_) bytes+=p.second->Bytes();
                if (meshes_.size()>=512 || bytes>=128u*1024u*1024u) {++stats.rejected_geometry;remove();record.retry_at=now+250;continue;}
                PhysX::ShapeDataT input{};input.UniqueKey=key;input.Shape=record.shape;input.Actor.mRigid=bodies[i];
                std::vector<PrunerPayload> payloads{key};std::vector<PhysX::ShapeDataT> preloaded{input};
                auto data=GetMeshData(payloads,[](const PhysX::ShapeDataT&){return false;},true,false,&preloaded);
                auto mesh=data.empty()?nullptr:scene.BuildLocal(std::move(data[0]));
                if (!mesh) {++stats.rejected_bounds;remove();record.geometry_key.clear();record.retry_at=now+250;continue;}
                cached=meshes_.emplace(geometry_key,std::move(mesh)).first;++stats.mesh_rebuilds;
            } else ++stats.cache_hits;
            if (refresh_geometry_key) record.geometry_key=geometry_key;
            const bool changed=!had_old || old->second.mesh!=cached->second || DynamicPoseChanged(old->second.pose,pose);
            if (!had_old) {++stats.added;pending_=true;}
            else if (changed) {
                ++stats.transform_updates;pending_=true;
            }
            auto& entry=desired_[key];entry.mesh=cached->second;
            // Compare against last submitted pose, not last sample: small motion
            // accumulates instead of silently freezing forever below threshold.
            if (changed) entry.pose=pose;
            entry.flags=record.shape.ShapeCore.mCore.mShapeFlags;
            entry.query=record.shape.ShapeCore.QueryFilterData;
            entry.simulation=record.shape.ShapeCore.SimulationFilterData;
        }
        stats.retained=desired_.size();
        if (stats.HasChanges()) last_change_=now;
        if (membership) next_membership_=now+px_dynamic_policy::MembershipInterval(
            PhysxGetRefreshIntervalMs(),stats.HasChanges(),now-last_change_);
        if (pending_ && scene.Publish(desired_)) pending_=false;
        if (membership) Evict();
        return true;
    }
};
} // namespace Physics
