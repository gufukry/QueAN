#include "spike_draw.h"
#include <fstream>
#include <iostream>
static bool Same(const nlohmann::json& a,const nlohmann::json& b){
 if(a.is_number()&&b.is_number())return std::fabs(a.get<double>()-b.get<double>())<0.0002;
 if(a.is_array()&&b.is_array()){
  if(a.size()!=b.size())return false;
  for(size_t i=0;i<a.size();++i)if(!Same(a[i],b[i]))return false;
  return true;
 }
 return a==b;
}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 ImFont text,icon;icon.icon=true;codv::spike::IconFont=&icon;
 int failures=0;
 // Panel is intentionally WBC-original now; the original-command oracle
 // remains relevant only for the unchanged world marker.
 std::ifstream world_file(argv[1]);nlohmann::json worlds;world_file>>worlds;
 for(const auto& fixture:worlds){
  const auto& kw=fixture["input"];ImDrawList draw;
  codv::spike::DrawWorldMarker(&draw,&text,ImVec2(300,400),kw.value("planted",true),true,
     kw.value("timer",true),20.125f,kw.value("distance",true)?std::sqrt(50.f):-1.f,kw.value("icon",false));
  if(!Same(draw.calls,fixture["commands"])){
   ++failures;std::cout<<"FAIL world "<<fixture["name"]<<"\nactual "<<draw.calls<<"\nexpect "<<fixture["commands"]<<"\n";
  }
 }
 std::cout<<worlds.size()<<" original ARM64 world command fixtures, cumulative failures: "<<failures<<"\n";
 return failures?1:0;
}
