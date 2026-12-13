#include "../coordinate_reader.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace coordinate_recovery;
using namespace coordinate_recovery::acquisition;
template<class T> T get() { T v{}; std::cin.read(reinterpret_cast<char*>(&v),sizeof v); if(!std::cin) throw std::runtime_error("truncated input"); return v; }
template<class T> void append(std::vector<std::uint8_t>& b,const T& v) {const auto* p=reinterpret_cast<const std::uint8_t*>(&v);b.insert(b.end(),p,p+sizeof v);}
struct Segment{Address address;std::vector<std::uint8_t> data;};
int main() {
 try {
  const auto count=get<std::uint32_t>();
  for(std::uint32_t test=0;test<count;++test) {
   const auto kind=get<std::uint8_t>(); const auto mode=get<std::uint8_t>(); (void)mode;
   const auto address=get<Address>(); const auto now=get<std::int64_t>();
   std::vector<Segment> segments; auto n=get<std::uint32_t>();
   while(n--) { Segment s; s.address=get<Address>(); auto size=get<std::uint32_t>();s.data.resize(size);std::cin.read(reinterpret_cast<char*>(s.data.data()),size);segments.push_back(std::move(s)); }
   MeshSelectionCache cache; n=get<std::uint32_t>();
   while(n--) {auto key=get<Address>(); MeshCacheEntry e; e.selected_mesh=get<Address>();e.last_good_nanoseconds=get<std::int64_t>();e.has_good_timestamp=get<std::uint8_t>();cache.entries[key]=e;}
   std::vector<std::pair<Address,std::uint64_t>> reads;
   MemoryReader memory=[&](Address a,void* out,std::size_t size){
    reads.emplace_back(a,size);
    for(const auto& s:segments) if(a>=s.address && a-s.address<=s.data.size() && size<=s.data.size()-(a-s.address)) {std::memcpy(out,s.data.data()+(a-s.address),size);return true;}
    return false;
   };
   std::vector<std::uint8_t> result;
   if(kind==0) { BonePositions out{}; const std::uint8_t ok=read_bones(memory,address,out);append(result,ok);append(result,out); }
   else if(kind==1 || kind==2) {Vec3 out{}; const std::uint8_t ok=kind==1?read_position_primary(memory,address,out):read_position_with_fallback(memory,address,out);append(result,ok);append(result,out);}
   else if(kind==3) {const auto d=inspect_mesh(memory,address);append(result,d.mesh);append(result,d.bone_data);append(result,d.count);append(result,d.capacity);append(result,std::uint8_t(d.pointer_valid));append(result,std::uint8_t(d.bones_valid));}
   else if(kind==4) {
    append(result,select_mesh(memory,cache,address,now));
    std::vector<Address> keys;for(const auto& x:cache.entries)keys.push_back(x.first);std::sort(keys.begin(),keys.end());
    append(result,static_cast<std::uint32_t>(keys.size()));
    for(const auto key:keys) {auto& e=cache.entries[key];append(result,key);append(result,e.selected_mesh);append(result,e.last_good_nanoseconds);append(result,std::uint8_t(e.has_good_timestamp));}
   } else throw std::runtime_error("invalid operation");
   const auto size=static_cast<std::uint32_t>(result.size()); std::cout.write(reinterpret_cast<const char*>(&size),sizeof size);std::cout.write(reinterpret_cast<const char*>(result.data()),size);
   const auto nr=static_cast<std::uint32_t>(reads.size()); std::cout.write(reinterpret_cast<const char*>(&nr),sizeof nr);
   for(auto [a,s]:reads) {std::cout.write(reinterpret_cast<const char*>(&a),sizeof a);std::cout.write(reinterpret_cast<const char*>(&s),sizeof s);}
  }
 } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
