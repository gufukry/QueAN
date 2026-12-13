#include "../coordinate_pipeline.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <map>
#include <limits>
using namespace coordinate_recovery;
namespace a = coordinate_recovery::acquisition;
namespace r = coordinate_recovery::reconstructed;
struct Memory {
    std::map<std::uint64_t, std::uint8_t> bytes;
    template<class T> void put(std::uint64_t at,const T& value) {
        auto p=reinterpret_cast<const std::uint8_t*>(&value);
        for(std::size_t i=0;i<sizeof(value);++i)bytes[at+i]=p[i];
    }
    void erase(std::uint64_t at,std::size_t n) {for(std::size_t i=0;i<n;++i)bytes.erase(at+i);}
    bool read(std::uint64_t at,void* out,std::size_t n) const {
        for(std::size_t i=0;i<n;++i)if(!bytes.count(at+i))return false;
        auto p=static_cast<std::uint8_t*>(out);
        for(std::size_t i=0;i<n;++i)p[i]=bytes.at(at+i);
        return true;
    }
};
constexpr std::uint64_t base=0x40000000,root=0x60000000,n70=0x60010000,
 scene=0x60020000,n30=0x60030000,self=0x60040000,owner=0x60050000,
 slots=0x60060000,state=0x60070000,actor=0x60080000,selfpos=0x60090000,
 targetpos=0x600a0000,mesh=0x600b0000,bones=0x600c0000,m0=0x600d0000,
 m1=0x600e0000,m2=0x600f0000,localstate=0x60100000;
void array(Memory& m,std::uint64_t at,std::uint64_t data,int count,int capacity){
 m.put(at,data);m.put(at+8,count);m.put(at+12,capacity);
}
void fixture(Memory&m){
 m.put(base+0xB7BA1F0,root);m.put(root+0x70,n70);m.put(n70+0x70,scene);
 m.put(root+0x30,n30);m.put(n30+0x2F8,self);m.put(scene+0x1c0,owner);
 array(m,owner+0x2e0,slots,1,1);m.put(slots,state);m.put(state+0x4e8,actor);
 m.put(base+0xB7D6928,m0);m.put(m0+0x10,m1);m.put(m1+8,m2);
 r::Matrix matrix{};matrix[0]=matrix[5]=matrix[10]=matrix[15]=1;m.put(m2+0x690,matrix);
 m.put(self+0x338,selfpos);m.put(selfpos+0x1f0,Vec3{0,0,0});
 m.put(actor+0x338,targetpos);m.put(targetpos+0x1f0,Vec3{1000,0,100});
 m.put(state+0x4d0,std::int32_t{123});m.put(actor+0x910,std::uint8_t{1});
 m.put(actor+0xe30,mesh);array(m,mesh+0x580,bones,75,75);
 a::Transform40 t;t.rotation[3]=1;t.translation={1000,0,100};t.scale={1,1,1};m.put(mesh+0x1e0,t);
 for(auto idx:a::kBoneIndices){a::Transform40 b;b.translation={0,0,idx==9?70.f:20.f};m.put(bones+idx*48,b);}
}
int main(){
 Memory m;fixture(m);r::Pipeline p([&](auto at,void* out,auto n){return m.read(at,out,n);});r::Frame f;
 assert(p.update(base,1,1000000000,f));assert(f.records.size()==1);
 assert(f.records[0].cached_scalar==123);assert(r::render_candidate(f.records[0]));
 assert(p.coordinate_cache().size()==1);assert(p.mesh_cache().entries.size()==1);
 // Broken primary position and bone data recover from the same 120ms snapshot.
 m.erase(targetpos+0x1f0,12);m.erase(bones+9*48,40);
 assert(p.update(base,1,1050000000,f));assert(r::render_candidate(f.records[0]));
 assert(f.records[0].position.x==1000);assert(f.records[0].bones[0].z==170);
 assert(p.update(base,1,1200000000,f));assert(!r::render_candidate(f.records[0]));
 assert(p.update(base,0,1210000000,f));assert(p.coordinate_cache().empty());
 fixture(m);assert(p.update(base,1,2000000000,f));
 // Invalid state slot aborts the frame and resets both caches.
 m.erase(slots,8);assert(!p.update(base,1,2050000000,f));assert(f.records.empty());
 assert(p.coordinate_cache().empty());assert(p.mesh_cache().entries.empty());
 fixture(m);assert(p.update(base,1,3000000000,f));
 // Invalid actor field skips one record while the frame still succeeds.
 m.erase(state+0x4e8,8);assert(p.update(base,1,3010000000,f));assert(f.records.empty());
 fixture(m);
 // Relation 3 forces rejection. Relation 1 admits a same-team entity.
 m.put(actor+0x910,std::uint8_t{3});assert(p.update(base,1,4000000000,f));assert(f.records.empty());
 m.put(self+0x8e8,localstate);m.put(localstate+0x4c0,std::int32_t{4});m.put(localstate+0x4c4,std::int32_t{7});
 m.put(state+0x4c0,std::int32_t{4});m.put(state+0x4c4,std::int32_t{7});
 m.put(actor+0x910,std::uint8_t{0});assert(p.update(base,1,4010000000,f));assert(f.records.empty());
 m.put(actor+0x910,std::uint8_t{1});assert(p.update(base,1,4020000000,f));assert(f.records.size()==1);
 m.put(actor+0x171c,std::int32_t{1});assert(p.update(base,1,4030000000,f));assert(f.records.empty());
 m.put(actor+0x171c,std::int32_t{0});assert(p.update(base,1,4040000000,f));assert(f.records.size()==1);
 // A zero-count list is accepted even with a null data pointer.
 array(m,owner+0x2e0,0,0,0);assert(p.update(base,1,4050000000,f));assert(f.records.empty());
 array(m,owner+0x2e0,slots,513,513);assert(!p.update(base,1,4060000000,f));
 fixture(m);assert(p.update(base,1,5000000000,f));
 // Context change drops a previously good cache, so broken bones cannot repair.
 constexpr std::uint64_t newscene=0x60200000;m.put(n70+0x70,newscene);m.put(newscene+0x1c0,owner);
 m.erase(bones+9*48,40);assert(p.update(base,1,5010000000,f));assert(f.scene==newscene);
 assert(f.records.size()==1&&!r::render_candidate(f.records[0]));assert(p.coordinate_cache().empty());
 // Low-level predicate paths used by admission (positive HP overrides state).
 constexpr std::uint64_t hp0=0x60300000,hp1=0x60310000,hp2=0x60320000;
 m.put(actor+0x6e8,hp0);m.put(hp0+0x158,hp1);m.put(hp1,hp2);
 m.put(hp2+0xec,50.f);m.put(hp2+0x184,100.f);m.put(actor+0x171c,std::int32_t{1});
 auto memory=[&](auto at,void*out,auto n){return m.read(at,out,n);};
 auto h=r::detail::health(memory,actor);assert(h.current_valid&&h.maximum_valid);
 assert(!r::detail::dead(memory,actor,state,h));
 m.put(hp2+0xec,0.f);h=r::detail::health(memory,actor);assert(r::detail::dead(memory,actor,state,h));
 m.put(hp2+0xec,std::numeric_limits<float>::infinity());
 m.put(actor+0x171c,std::int32_t{3});m.put(state+0x528,std::int32_t{2});
 h=r::detail::health(memory,actor);assert(!h.current_valid&&r::detail::dead(memory,actor,state,h));
 // Fallback team pair replaces a failed/nonpositive primary pair.
 m.put(state+0x4c0,std::int32_t{0});m.put(actor+0x16c8,std::int32_t{10});m.put(actor+0x16c4,std::int32_t{-1});
 auto t=r::detail::team(memory,state,actor);assert(t.first==10&&t.second==-1&&t.first_valid&&t.second_valid);
 // Matrix must contain a finite value larger than 1e-6, with all entries finite.
 r::Matrix z{};m.put(m2+0x690,z);assert(!r::detail::matrix(memory,base,z));
 z[0]=1;z[15]=std::numeric_limits<float>::quiet_NaN();m.put(m2+0x690,z);
 assert(!r::detail::matrix(memory,base,z));
 std::cout<<"pipeline synthetic checks passed\n";
}
