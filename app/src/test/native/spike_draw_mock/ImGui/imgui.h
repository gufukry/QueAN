#pragma once
// Command-capture seam only. Real ImGui atlas/geometry is tested separately.
#include "json.hpp"
#include <cstdint>
#include <cstring>
using ImU32=uint32_t;
using ImWchar=uint16_t;
constexpr ImU32 IM_COL32_A_MASK=0xff000000;
struct ImVec2 { float x,y; ImVec2(float a=0,float b=0):x(a),y(b){} };
struct ImFontGlyph { float X0=1,Y0=2,X1=17,Y1=18; };
struct ImFontBaked { float Size=20; ImFontGlyph glyph; ImFontGlyph* FindGlyphNoFallback(ImWchar){return &glyph;} };
struct ImFont {
 bool icon=false; ImFontBaked baked;
 ImFontBaked* GetFontBaked(float){return &baked;}
 ImVec2 CalcTextSizeA(float size,float,float,const char* t){
  size_t count=0;for(;*t;++t)count+=((static_cast<unsigned char>(*t)&0xc0)!=0x80);
  return {float(count)*size*.5f,size};
 }
};
struct ImDrawList {
 nlohmann::json calls=nlohmann::json::array();
 void AddRectFilled(ImVec2 a,ImVec2 b,ImU32 c,float r){calls.push_back({"rect",{a.x,a.y,b.x,b.y,c,r}});}
 void AddRect(ImVec2 a,ImVec2 b,ImU32 c,float r){calls.push_back({"outline",{a.x,a.y,b.x,b.y,c,r}});}
 void AddCircle(ImVec2 p,float r,ImU32 c,int seg,float w){calls.push_back({"circle",{p.x,p.y,r,c,seg,w}});}
 void AddCircleFilled(ImVec2 p,float r,ImU32 c,int seg){calls.push_back({"disc",{p.x,p.y,r,c,seg}});}
 void PathArcTo(ImVec2 p,float r,float a,float b,int seg){calls.push_back({"arc",{p.x,p.y,r,a,b,seg}});}
 void PathStroke(ImU32 c,int flags,float w){calls.push_back({"stroke",{c,flags,w}});}
 void AddText(ImFont* f,float sz,ImVec2 p,ImU32 c,const char* t){calls.push_back({"text",{f->icon,sz,p.x,p.y,c,t}});}
 void AddTriangleFilled(ImVec2 a,ImVec2 b,ImVec2 c,ImU32 col){calls.push_back({"triangle",{a.x,a.y,b.x,b.y,c.x,c.y,col}});}
};
