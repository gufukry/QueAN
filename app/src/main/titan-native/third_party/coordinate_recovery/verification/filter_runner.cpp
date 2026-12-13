#include "../coordinate_filter.hpp"
#include <algorithm>
#include <iostream>
#include <vector>
using namespace coordinate_recovery;
template<class T> void rd(T& x){std::cin.read(reinterpret_cast<char*>(&x),sizeof x);}
template<class T> void wr(const T& x){std::cout.write(reinterpret_cast<const char*>(&x),sizeof x);}
void read_entry(CacheEntry& e){rd(e.position);rd(e.relative_bones);rd(e.cached_scalar);rd(e.timestamp_ns);rd(e.initialized);}
void write_entry(const CacheEntry& e){wr(e.position);wr(e.relative_bones);wr(e.cached_scalar);wr(e.timestamp_ns);wr(e.initialized);}
int main(){
 std::uint32_t cases;rd(cases);
 while(cases--){
  std::uint8_t enabled,selfvalid;std::uint64_t self;Vec3 pos;std::int64_t now;
  rd(enabled);rd(selfvalid);rd(self);rd(pos);rd(now);
  std::uint32_t n;rd(n);std::vector<EntityRecord> e(n);for(auto& x:e)rd(x);
  CoordinateCache c;rd(n);while(n--){std::uint64_t id;rd(id);read_entry(c[id]);}
  filter_coordinates(c,enabled,e.data(),e.size(),self,pos,selfvalid,now);
  n=e.size();wr(n);for(auto& x:e)wr(x);
  std::vector<std::uint64_t> keys;for(auto& kv:c)keys.push_back(kv.first);
  std::sort(keys.begin(),keys.end());n=keys.size();wr(n);
  for(auto id:keys){wr(id);write_entry(c.at(id));}
 }
 return !std::cin || !std::cout;
}
