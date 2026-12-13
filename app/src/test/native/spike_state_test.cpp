#include "spike_reader.h"
#include "spike_sites.h"
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <limits>
#include "spike_oracle_fixtures.inc"

using namespace codv::spike;
static int failures=0;
static void Check(bool ok,const char* label) {if(!ok){++failures;std::printf("FAIL %s\n",label);}}
struct Memory {
    std::unordered_map<uintptr_t,uint8_t> bytes;
    uintptr_t denied=0;
    template<class T> void Put(uintptr_t a,T v){for(size_t i=0;i<sizeof(v);++i)bytes[a+i]=reinterpret_cast<uint8_t*>(&v)[i];}
    bool readv(uintptr_t a,void* p,size_t n){
        if(denied>=a && denied<a+n)return false;
        for(size_t i=0;i<n;++i){if(!bytes.count(a+i))return false;static_cast<uint8_t*>(p)[i]=bytes[a+i];}return true;
    }
};
constexpr uintptr_t actor=0x40000000,world=0x40020000,game=0x40030000,timer=0x40040000;
static void Populate(Memory& m,const Sample& s){
    namespace O=UE4::Offsets::SpikeActor;
    for(uintptr_t i=O::PlantDuration;i<O::Extension+4;++i)m.Put<uint8_t>(actor+i,0);
    m.Put(world+UE4::Offsets::UWorld::GameState,game);
    m.Put(game+UE4::Offsets::AGameStateBase::ReplicatedWorldTimeSeconds,s.world_time);
    m.Put(actor+O::SpawnTime,s.spawn_time);m.Put(actor+O::PlantDuration,s.plant_duration);
    m.Put(actor+O::DefuseDuration,s.defuse_duration);m.Put<uint8_t>(actor+O::Defusing,s.defusing);
    m.Put<uint8_t>(actor+O::Defused,s.defused);m.Put(actor+O::DefuseStart,s.defuse_start);
    m.Put(actor+O::Extension,s.extension);m.Put(actor+O::FuseStart,s.fuse_start);m.Put(actor+O::FuseEnd,s.fuse_end);
    m.Put(actor+O::Timer,s.timer_present?timer:uintptr_t(0));
    m.Put<uint8_t>(timer+O::TimerFinished,s.timer_finished);m.Put(timer+O::TimerStart,s.timer_start);
}
static bool Same(const Result& a,const Result& b){
    if(a.active!=b.active)return false;
    if(!a.active)return true; // Original global leaves unused fields stale when inactive.
    return a.defusing==b.defusing && a.can_defuse==b.can_defuse && a.half==b.half &&
       std::fabs(a.remaining-b.remaining)<0.0002f && std::fabs(a.total-b.total)<0.0002f &&
       std::fabs(a.life-b.life)<0.0002f && std::fabs(a.progress-b.progress)<0.0002f &&
       std::fabs(a.required-b.required)<0.0002f;
}
int main(){
    ClockState c{};Memory m;
    for(const auto& f:kFixtures){
        if(f.reset) c={};
        Populate(m,f.sample);
        const auto raw=ReadActorSample(&m,actor,ReadWorldTime(&m,world));
        const auto actual=Evaluate(raw,f.now,c);
        if(!Same(actual,f.expected)){
            Check(false,f.name);
            std::printf("actual active=%d time=%.6f progress=%.6f half=%d can=%d total=%.4f required=%.4f\n",
                actual.active,actual.remaining,actual.progress,actual.half,actual.can_defuse,actual.total,actual.required);
            std::printf("expect active=%d time=%.6f progress=%.6f half=%d can=%d total=%.4f required=%.4f\n",
                f.expected.active,f.expected.remaining,f.expected.progress,f.expected.half,f.expected.can_defuse,f.expected.total,f.expected.required);
        }
    }
    Populate(m,kFixtures[0].sample);c={};
    m.denied=actor+UE4::Offsets::SpikeActor::Defused;
    Check(!Evaluate(ReadActorSample(&m,actor,110),1000,c).active,"failed state read must not render");
    m.denied=0;auto s=ReadActorSample(&m,actor,110);auto a=Evaluate(s,1000,c);
    Check(a.active&&std::fabs(a.remaining-35)<0.001f,"real actor clock works without animation instance");
    s.defuse_duration=3.5f;s.defusing=false;a=Evaluate(s,1000,c);
    Check(!a.defusing&&a.progress==0.5f&&DefuseRemaining(a)==3.5f,"half stopped preserves checkpoint, not active defuse");
    s.world_time=5;s.spawn_time=0;s.plant_duration=0;s.fuse_start=0;s.fuse_end=0;
    Check(!Evaluate(s,1001,c).active,"world rollback clears previous round");
    Populate(m,kFixtures[0].sample);m.Put<uint8_t>(actor+UE4::Offsets::SpikeActor::Defusing,255);
    Check(!ReadActorSample(&m,actor,110).valid,"corrupt bool rejected");
    m.Put<uint8_t>(actor+UE4::Offsets::SpikeActor::Defusing,0);
    m.Put(actor+UE4::Offsets::SpikeActor::FuseEnd,std::numeric_limits<float>::quiet_NaN());
    Check(!ReadActorSample(&m,actor,110).valid,"NaN end time rejected");
    Check(ResolveSite(0,1000,1000)==0,"unknown map remains unknown");
    for(const auto& r:kSites) Check(ResolveSite(r.map,(r.min_x+r.max_x)/2,(r.min_y+r.max_y)/2)==r.site,"original site rectangle");
    std::printf("%zu original ARM64 fixtures + reader/reset/site guards: %d failures\n",sizeof(kFixtures)/sizeof(*kFixtures),failures);
    return failures?1:0;
}
