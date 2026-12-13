// Controlled remote-memory fixtures and real production Embree instances.
// No kernel driver, game memory, overlay or input injection is used.
#include "include/VectorStruct.h"
#include "Game/PhysX.h"
#include "CODV/game/visibility/layer_ray_cache.h"
#include <cassert>
#include <map>

FGameData GameData{};
namespace {
std::map<uint64_t,std::vector<uint8_t>> memory;
uint64_t fail_begin=0,fail_end=0;
size_t bytes_read=0,read_count=0;
std::mutex gate_mutex;
std::condition_variable gate_cv;
bool intercept=false,entered=false,released=false;
constexpr uint64_t instance=0x100000,remote_scene=0x200000;
constexpr uint64_t scene_array=0x300000,actor_array=0x310000;
constexpr uint64_t actor=0x400000,shape=0x500000;
template<class T> void Put(uint64_t address,const T& value) {
    auto& b=memory[address];b.resize(sizeof(T));std::memcpy(b.data(),&value,sizeof(T));
}
void SetMembers(bool present) {
    Put(remote_scene+RigidActors,TArray<uint64_t>{actor_array,present?1:0,present?1:0});
    Put(actor_array,actor);
    static uint32_t timestamp=1;
    Put(remote_scene+kNpSceneTimestamp0Offset,++timestamp);
    Put(remote_scene+kNpSceneTimestamp0Offset+sizeof(PhysX::PrunerExtT),timestamp);
}
void SetBody(float y,physx::PxQuat rotation=physx::PxQuat(physx::PxIdentity)) {
    PhysX::BodyCoreT body{};
    body.mCore.mBodyToWorld=physx::PxTransform(physx::PxVec3(100,y,0),rotation);
    body.mBodyToActor=physx::PxTransform(physx::PxIdentity);
    Put(actor+offsetof(PhysX::BodyT,mRigid),body);
}
PhysX::ShapeT Box(float longest=100) {
    PhysX::ShapeT s{};
    s.ShapeCore.mCore.transform=physx::PxTransform(physx::PxIdentity);
    s.ShapeCore.mCore.mShapeFlags=px_filter::kShapeSceneQuery;
    s.ShapeCore.QueryFilterData.word1=1u<<18;
    PhysX::PxBoxGeometry box{};box.mType=PxGeometryType::eBOX;
    box.mHalfExtents=physx::PxVec3(5,longest/2,50);
    std::memcpy(s.ShapeCore.mCore.geometry.mGeometry.box,&box,sizeof(box));
    return s;
}
void Baseline() {
    memory.clear();fail_begin=fail_end=0;
    SetTargetPid(1);SetPhysxInstancePtr(instance);PhysxSetCurrentStaticMapKey(1);
    PhysxSetDynamicInterest(0,0,0,2000);
    Put(instance+8,TArray<uint64_t>{scene_array,1,1});Put(scene_array,remote_scene);
    PhysxActorScanView view{};view.actor_type=6;view.shape_ptr=shape;view.shape_count=1;
    Put(actor,view);Put(shape,Box());SetBody(0);SetMembers(true);
}
bool Hit(Physics::DynamicInstanceScene& scene,float y=0) {
    physx::PxVec3 from(0,y,0),to(200,y,0);bool available=false;
    const auto hit=scene.Raycast(from,to,0,&available);assert(available);
    return hit.hit.geomID!=RTC_INVALID_GEOMETRY_ID;
}
DynamicRigidUpdateStats Tick(Physics::DynamicRigidScanner& scanner,Physics::DynamicInstanceScene& scene,bool wake=false) {
    if (wake) PhysxWakeDynamic();
    DynamicRigidUpdateStats s{};assert(scanner.Tick(scene,s));return s;
}
void TestScanner() {
    Baseline();Physics::DynamicInstanceScene scene;Physics::DynamicRigidScanner scanner;
    auto s=Tick(scanner,scene);assert(s.added==1 && s.mesh_rebuilds==1 && Hit(scene));
    const auto first=scene.Generation();
    s=Tick(scanner,scene);assert(!s.HasChanges() && scene.Generation()==first);
    SetBody(200);s=Tick(scanner,scene);
    assert(s.mesh_rebuilds==0 && s.transform_updates==1 && !Hit(scene) && Hit(scene,200));
    // Rotation must affect the instance without fetching/triangulating a mesh.
    SetBody(0,physx::PxQuat(1.57079632679f,physx::PxVec3(0,0,1)));
    s=Tick(scanner,scene);assert(s.mesh_rebuilds==0 && Hit(scene) && !Hit(scene,30));
    SetBody(0);Tick(scanner,scene);const auto micro=scene.Generation();
    for(int i=1;i<=6;++i) {SetBody(float(i)*.025f);Tick(scanner,scene);}
    assert(scene.Generation()>micro); // small samples accumulate against committed pose
    SetMembers(false);s=Tick(scanner,scene);assert(s.removed==1 && !Hit(scene));
    SetBody(0);Put(shape,Box(200));SetMembers(true);s=Tick(scanner,scene);
    assert(s.added==1 && s.mesh_rebuilds==1 && Hit(scene)); // same addresses, new geometry
    SetBody(200);PhysxSetCurrentStaticMapKey(2);s=Tick(scanner,scene);
    assert(!Hit(scene) && Hit(scene,200)); // no geometry from old map at old pose
    // Failed pose reads keep a bounded grace, never interpret zeros as a transform.
    fail_begin=actor+offsetof(PhysX::BodyT,mRigid);fail_end=fail_begin+sizeof(PhysX::BodyCoreT);
    s=Tick(scanner,scene);assert(s.read_failures && Hit(scene,200));
    std::this_thread::sleep_for(std::chrono::milliseconds(510));
    s=Tick(scanner,scene);assert(!Hit(scene,200));
    fail_begin=fail_end=0;Tick(scanner,scene);assert(Hit(scene,200));
    // Filter changes remove the instance, with no new local mesh allocations.
    auto pawn=Box();pawn.ShapeCore.QueryFilterData.word3=px_filter::ECC_Pawn<<21;
    Put(shape,pawn);s=Tick(scanner,scene,true);assert(s.rejected_filter && !Hit(scene,200));
    auto trigger=Box();trigger.ShapeCore.mCore.mShapeFlags|=px_filter::kShapeTrigger;
    Put(shape,trigger);s=Tick(scanner,scene,true);assert(s.rejected_filter && !Hit(scene,200));
    auto small=Box(10);auto& g=reinterpret_cast<PhysX::PxBoxGeometry&>(small.ShapeCore.mCore.geometry.mGeometry);
    g.mHalfExtents=physx::PxVec3(5,5,5);
    Put(shape,small);s=Tick(scanner,scene,true);assert(s.rejected_geometry && !Hit(scene,200));
    Put(shape,Box());Tick(scanner,scene,true);assert(Hit(scene,200));
    SetMembers(false);Tick(scanner,scene);assert(!Hit(scene,200));
    puts("PASS dynamic scanner: add, idle, translation, rotation, micro-motion, destroy/reuse, map reset, bounded failed-read grace, filters");
}
void TestCommitIsolation() {
    Baseline();Physics::DynamicInstanceScene scene;Physics::DynamicRigidScanner scanner;
    Tick(scanner,scene);const auto generation=scene.Generation();
    {std::lock_guard<std::mutex> lock(gate_mutex);intercept=true;entered=released=false;}
    SetBody(200);
    std::thread writer([&]{Tick(scanner,scene);});
    {std::unique_lock<std::mutex> lock(gate_mutex);
     assert(gate_cv.wait_for(lock,std::chrono::seconds(3),[]{return entered;}));}
    const auto start=std::chrono::steady_clock::now();
    for(int i=0;i<1000;++i) {assert(Hit(scene));assert(!Hit(scene,200));}
    const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
    assert(scene.Generation()==generation && us<50000);
    {std::lock_guard<std::mutex> lock(gate_mutex);released=true;intercept=false;gate_cv.notify_all();}
    writer.join();assert(!Hit(scene) && Hit(scene,200) && scene.Generation()>generation);
    printf("PASS snapshot isolation: 2000 rays during paused commit in %lld us, old snapshot retained\n",(long long)us);
}
void TestMeshResources() {
    constexpr uint64_t resource=0x600000,vertices=0x610000,indices=0x620000,hull=0x630000;
    Baseline();Physics::DynamicInstanceScene scene;Physics::DynamicRigidScanner scanner;
    auto triangle=Box();PhysX::PxTriangleMeshGeometryT tg{};tg.mType=PxGeometryType::eTRIANGLEMESH;
    tg.Scale.scale=physx::PxVec3(1,2,1);tg.Scale.rotation=physx::PxQuat(physx::PxIdentity);
    tg.mTriangleMesh=reinterpret_cast<PhysX::TriangleMeshT*>(resource);
    std::memcpy(triangle.ShapeCore.mCore.geometry.mGeometry.mesh,&tg,sizeof(tg));
    PhysX::TriangleMeshT header{};header.mNbVertices=3;header.mNbTriangles=1;header.Flags=2;
    header.Vertices=reinterpret_cast<physx::PxVec3*>(vertices);header.mTriangles=reinterpret_cast<void*>(indices);
    Put(resource,header);Put(vertices,std::array<physx::PxVec3,3>{{{0,-30,-50},{0,30,-50},{0,0,50}}});
    Put(indices,std::array<uint16_t,3>{0,1,2});Put(shape,triangle);
    auto s=Tick(scanner,scene);assert(s.mesh_rebuilds==1 && Hit(scene));
    auto meshes=scene.GetNearMesh(FVector{100,0,0},1000000);
    assert(meshes.size()==1 && meshes[0]->Vertices.size()==3 && meshes[0]->Vertices[0].y==-60);
    SetBody(200);s=Tick(scanner,scene);assert(s.mesh_rebuilds==0 && Hit(scene,200));
    // Structural buffer identity/count change must invalidate the geometry key.
    Put(indices+0x100,std::array<uint16_t,3>{0,2,1});header.mTriangles=reinterpret_cast<void*>(indices+0x100);
    Put(resource,header);s=Tick(scanner,scene,true);assert(s.mesh_rebuilds==1 && Hit(scene,200));
    // Failed buffer read is not valid zero geometry and must not retry every pose pulse.
    header.Vertices=reinterpret_cast<physx::PxVec3*>(vertices+0x100);Put(resource,header);
    s=Tick(scanner,scene,true);assert(s.rejected_bounds && !Hit(scene,200));
    const auto requests=read_count;s=Tick(scanner,scene);assert(s.mesh_rebuilds==0 && read_count-requests<=5);
    // Convex tetrahedron stored in the production packed hull layout.
    auto convex=Box();PhysX::PxConvexMeshGeometryT cg{};cg.mType=PxGeometryType::eCONVEXMESH;
    cg.Scale.scale=physx::PxVec3(1,2,1);cg.Scale.rotation=physx::PxQuat(physx::PxIdentity);
    cg.ConvexMesh=reinterpret_cast<PhysX::ConvexMeshT*>(resource+0x1000);
    std::memcpy(convex.ShapeCore.mCore.geometry.mGeometry.convex,&cg,sizeof(cg));
    PhysX::ConvexMeshT ch{};ch.HullData.PolygonsNb=4;ch.HullData.HullVerticesNb=4;
    ch.HullData.mNbEdges=PhysX::PxBitAndWord(6);ch.HullData.mPolygons=reinterpret_cast<PhysX::HullPolygonDataT*>(hull);
    Put(resource+0x1000,ch);
    std::array<PhysX::HullPolygonDataT,4> polygons{};
    for(int i=0;i<4;++i) {polygons[i].mNbVerts=3;polygons[i].mVRef8=i*3;}
    Put(hull,polygons);
    Put(reinterpret_cast<uint64_t>(ch.HullData.getHullVertices()),
        std::array<physx::PxVec3,4>{{{0,-30,-50},{0,30,-50},{0,0,50},{20,0,0}}});
    Put(reinterpret_cast<uint64_t>(ch.HullData.getVertexData8()),
        std::array<uint8_t,12>{0,1,2,0,3,1,1,3,2,2,3,0});
    Put(shape,convex);SetBody(0);s=Tick(scanner,scene,true);assert(s.mesh_rebuilds==1 && Hit(scene));
    meshes=scene.GetNearMesh(FVector{100,0,0},1000000);
    assert(meshes.size()==1 && meshes[0]->Vertices[0].y==-60 && meshes[0]->Indices.size()==12);
    SetBody(200);s=Tick(scanner,scene);assert(s.mesh_rebuilds==0 && Hit(scene,200));
    // Malformed polygon cannot underflow triangulation or leak an old occluder.
    polygons[0].mNbVerts=2;polygons[1].mNbVerts=polygons[2].mNbVerts=polygons[3].mNbVerts=0;
    ch.HullData.mPolygons=reinterpret_cast<PhysX::HullPolygonDataT*>(hull+0x1000);
    Put(resource+0x1000,ch);Put(hull+0x1000,polygons);
    s=Tick(scanner,scene,true);assert(s.rejected_bounds && !Hit(scene,200));
    puts("PASS triangle/convex: local scale, 16-bit indices, transform-only movement, buffer reuse invalidation, failed reads, malformed hull");
}
void TestHeightFieldBounds() {
    Baseline();
    constexpr uint64_t resource=0x700000,samples=0x710000;
    PhysX::PxHeightFieldGeometryT geometry{};
    geometry.mType=PxGeometryType::eHEIGHTFIELD;
    geometry.mHeightField=reinterpret_cast<PhysX::HeightFieldT*>(resource);
    geometry.RowScale=geometry.ColumnScale=100;geometry.HeightScale=2;
    PhysX::ShapeDataT input{};input.UniqueKey={shape,actor};
    input.Shape=Box();input.Actor.mRigid.mCore.mBodyToWorld=physx::PxTransform(physx::PxIdentity);
    input.Actor.mRigid.mBodyToActor=physx::PxTransform(physx::PxIdentity);
    std::memcpy(input.Shape.ShapeCore.mCore.geometry.mGeometry.heightfield,&geometry,sizeof(geometry));
    PhysX::HeightFieldT header{};header.mData.Rows=header.mData.Columns=2;
    header.mNbSamples=4;header.mData.mSamples=reinterpret_cast<PhysX::PxHeightFieldSampleT*>(samples);
    std::array<PhysX::PxHeightFieldSampleT,4> data{};
    for(auto& sample:data) sample.mHeight=10;
    Put(samples,data);
    const auto load=[&] {
        Put(resource,header);
        std::vector<PrunerPayload> objects{{shape,actor}};
        std::vector<PhysX::ShapeDataT> preloaded{input};
        return GetMeshData(objects,[](const PhysX::ShapeDataT&){return false;},false,true,&preloaded);
    };
    auto meshes=load();assert(meshes.size()==1 && meshes[0].Vertices.size()==4 && meshes[0].Indices.size()==6);
    assert(meshes[0].Vertices[0].y==20);
    Physics::VisibleScene<uint64_t,Int64Hash> terrain(Physics::int64Extractor);
    terrain.UpdateMesh(std::move(meshes),{});
    physx::PxVec3 from{25,100,25},to{25,-100,25};bool available=false;
    const auto hit=terrain.Raycast(from,to,0,&available);
    assert(available && hit.hit.geomID!=RTC_INVALID_GEOMETRY_ID);
    from.x=to.x=200;
    assert(terrain.Raycast(from,to,0,&available).hit.geomID==RTC_INVALID_GEOMETRY_ID && available);
    header.mNbSamples=3;assert(load().empty()); // dimensions exceed declared samples
    header.mNbSamples=4;header.mData.Rows=UINT32_MAX;assert(load().empty());
    header.mData.Rows=1;assert(load().empty()); // no quads, no unsigned underflow
    header.mData.Rows=header.mData.Columns=1024;header.mNbSamples=1024*1024;
    assert(load().empty()); // sample count fits but expanded indices exceed the cap
    header.mData.Rows=header.mData.Columns=2;header.mNbSamples=4;
    fail_begin=samples;fail_end=samples+sizeof(data);assert(load().empty());
    fail_begin=fail_end=0;
    Put(samples,std::array<PhysX::PxHeightFieldSampleT,3>{});assert(load().empty()); // partial read
    Put(samples,data);geometry.RowScale=NAN;
    std::memcpy(input.Shape.ShapeCore.mCore.geometry.mGeometry.heightfield,&geometry,sizeof(geometry));
    assert(load().empty());
    puts("PASS HeightField: terrain hit/miss, dimensions/sample mismatch, huge expansion, failed/partial reads, invalid scale");
}
void TestCacheAndPolicy() {
    using C=codv::visibility::LayerRayCache;C cache;
    auto key=C::Key::From({0,0,0,100,0,0});auto epoch=cache.Epoch();bool blocked=false;
    cache.Store(key,0,1,100,epoch,true);cache.Store(key,1,2,100,epoch,false);cache.Store(key,2,3,100,epoch,true);
    assert(!cache.Lookup(key,0,2,110,25,epoch,blocked)); // dynamic-only change
    assert(cache.Lookup(key,1,2,110,1000,epoch,blocked) && !blocked);
    assert(cache.Lookup(key,2,3,110,1000,epoch,blocked) && blocked);
    assert(!cache.Lookup(key,0,1,125,25,epoch,blocked));
    auto nearby=C::Key::From({0,0,0,100,.001f,0});assert(!cache.Lookup(nearby,2,3,110,1000,epoch,blocked));
    cache.Clear();cache.Store(key,2,3,120,epoch,true);
    assert(!cache.Lookup(key,2,3,121,1000,cache.Epoch(),blocked)); // late old ray cannot repopulate
    assert(px_dynamic_policy::ValidBounds(1,300,200));assert(!px_dynamic_policy::ValidBounds(10,10,10));
    assert(!px_dynamic_policy::ValidBounds(NAN,100,100));assert(!px_dynamic_policy::ValidBounds(30000,100,100));
    assert(px_dynamic_policy::MembershipInterval(250,true,0)==50);
    assert(px_dynamic_policy::MembershipInterval(250,false,500)==125);
    assert(px_dynamic_policy::MembershipInterval(250,false,1500)==250);
    assert(!px_dynamic_policy::InsideRadius(3500,100,2000,false));
    assert(px_dynamic_policy::InsideRadius(3000,100,2000,true));
    auto& manager=GetStaticCacheManager();
    PhysxCacheStatus stale{};stale.map_sig=7;stale.has_cache=true;stale.using_cache=true;
    stale.building=true;stale.progress=.75f;manager.UpdateStatus(stale);
    manager.MarkLiveFallback(9,false);
    const auto live=manager.GetStatus();
    assert(live.map_sig==9 && !live.has_cache && !live.using_cache &&
           !live.building && live.progress==0.f);
    puts("PASS layer cache: separate generations, exact endpoints, TTL, reset epoch; bounds, cadence, radius hysteresis");
}
void PrintPrivateLayouts() {
    // Source ABI evidence only, not proof that a live game's private ABI agrees.
    using namespace PhysX;
    const auto body_core=offsetof(BodyT,mRigid);
    const auto shape_core=offsetof(ShapeT,ShapeCore);
    const auto shape_pxcore=shape_core+offsetof(ShapeCoreT,mCore);
    printf("SOURCE_ABI Body core=0x%zx world=0x%zx body_to_actor=0x%zx size=0x%zx\n",
        body_core,body_core+offsetof(BodyCoreT,mCore)+offsetof(PxsRigidCoreT,mBodyToWorld),
        body_core+offsetof(BodyCoreT,mBodyToActor),sizeof(BodyT));
    printf("SOURCE_ABI Shape query=0x%zx simulation=0x%zx pose=0x%zx flags=0x%zx geometry=0x%zx size=0x%zx\n",
        shape_core+offsetof(ShapeCoreT,QueryFilterData),shape_core+offsetof(ShapeCoreT,SimulationFilterData),
        shape_pxcore+offsetof(PxShapeCoreT,transform),shape_pxcore+offsetof(PxShapeCoreT,mShapeFlags),
        shape_pxcore+offsetof(PxShapeCoreT,geometry),sizeof(ShapeT));
    printf("SOURCE_ABI Triangle vertices_count=0x%zx triangles_count=0x%zx vertices=0x%zx indices=0x%zx aabb=0x%zx flags=0x%zx size=0x%zx\n",
        offsetof(TriangleMeshT,mNbVertices),offsetof(TriangleMeshT,mNbTriangles),offsetof(TriangleMeshT,Vertices),
        offsetof(TriangleMeshT,mTriangles),offsetof(TriangleMeshT,mAABB),offsetof(TriangleMeshT,Flags),sizeof(TriangleMeshT));
    printf("SOURCE_ABI Convex hull=0x%zx hull_vertices_count=0x%zx polygons_count=0x%zx polygons=0x%zx polygon_size=0x%zx\n",
        offsetof(ConvexMeshT,HullData),offsetof(ConvexMeshT,HullData)+offsetof(ConvexHullDataT,HullVerticesNb),
        offsetof(ConvexMeshT,HullData)+offsetof(ConvexHullDataT,PolygonsNb),
        offsetof(ConvexMeshT,HullData)+offsetof(ConvexHullDataT,mPolygons),sizeof(HullPolygonDataT));
    printf("SOURCE_ABI HeightField rows=0x%zx columns=0x%zx samples=0x%zx stride=0x%zx samples_count=0x%zx sample_size=0x%zx\n",
        offsetof(HeightFieldT,mData)+offsetof(HeightFieldDataT,Rows),offsetof(HeightFieldT,mData)+offsetof(HeightFieldDataT,Columns),
        offsetof(HeightFieldT,mData)+offsetof(HeightFieldDataT,mSamples),offsetof(HeightFieldT,mSampleStride),
        offsetof(HeightFieldT,mNbSamples),sizeof(PxHeightFieldSampleT));
    printf("SOURCE_ABI scene timestamp0=0x%zx timestamp1=0x%zx pruner_ext_size=0x%zx\n",
        size_t(kNpSceneTimestamp0Offset),size_t(kNpSceneTimestamp0Offset)+sizeof(PrunerExtT),sizeof(PrunerExtT));
}
} // namespace
extern "C" int physx_driver_read_memory(int,uint64_t address,void* out,size_t size) {
    ++read_count;bytes_read+=size;
    if (fail_begin && address<fail_end && address+size>fail_begin) return 0;
    auto it=memory.upper_bound(address);if(it==memory.begin()) return 0;--it;
    const auto offset=address-it->first;
    if(offset>it->second.size() || size>it->second.size()-offset) return 0;
    std::memcpy(out,it->second.data()+offset,size);return 1;
}
extern "C" int physx_driver_batch_read(int pid,PhysxDriverBatchReadOp* ops,size_t count) {
    for(size_t i=0;i<count;++i) ops[i].result=physx_driver_read_memory(pid,ops[i].remote_va,
        reinterpret_cast<void*>(ops[i].local_va),ops[i].size)==1?0:-1;
    return 1;
}
extern "C" void __real_rtcCommitScene(RTCScene);
extern "C" void __wrap_rtcCommitScene(RTCScene scene) {
    {std::unique_lock<std::mutex> lock(gate_mutex);
     if(intercept) {entered=true;gate_cv.notify_all();gate_cv.wait(lock,[]{return released;});}}
    __real_rtcCommitScene(scene);
}
int main() {
    PrintPrivateLayouts();
    TestCacheAndPolicy();TestScanner();TestMeshResources();TestHeightFieldBounds();TestCommitIsolation();
    printf("ALL DYNAMIC HYBRID FIXTURES PASSED; mock requests=%zu bytes=%zu (not game performance)\n",read_count,bytes_read);
}
