#include "spike_draw.h"
#include <iostream>
#include <string>

using namespace codv::spike;

static bool HasText(const ImDrawList& dl, const std::string& value) {
    for (const auto& call : dl.calls)
        if (call[0] == "text" && call[1][5] == value) return true;
    return false;
}

static bool HasColor(const ImDrawList& dl, ImU32 color) {
    for (const auto& call : dl.calls) {
        const auto& args = call[1];
        if (call[0] == "rect" && args[4] == color) return true;
        if (call[0] == "text" && args[4] == color) return true;
    }
    return false;
}

int main() {
    const PanelPalette p{1,2,3,4,5,6,7,8,9,10};
    ImFont font;
    PanelInput input{};
    int failures=0;
    auto check=[&](bool ok,const char* name){if(!ok){++failures;std::cerr<<"FAIL "<<name<<"\n";}};
    ImDrawList hidden;
    DrawPanel(&hidden,&font,input,ImVec2(0,0),1.f,p);
    check(hidden.calls.empty(),"inactive card hidden");

    input.active=true; input.remaining=20.25f; input.total=45.f;
    input.defuse_remaining=7.f; input.site=1; input.distance_m=10.f;
    ImDrawList normal;
    DrawPanel(&normal,&font,input,ImVec2(100,200),1.f,p);
    check(HasText(normal,"爆能器")&&HasText(normal,"A"),"header and site");
    check(HasText(normal,"20.25")&&HasText(normal,"拆除需要 7.00 秒"),"timer and defuse duration");
    check(HasText(normal,"近距离 10 米")&&HasColor(normal,p.warn),"near warning");
    check(HasText(normal,"可以拆除")&&HasColor(normal,p.accent),"safe state");
    check(normal.calls[0][0]=="rect"&&normal.calls[0][1][0]==100.f&&
          normal.calls[0][1][1]==204.f,"shadow stays within hitbox");

    input.defusing=true; input.defuse_remaining=3.5f; input.distance_m=50.f;
    ImDrawList defusing;
    DrawPanel(&defusing,&font,input,ImVec2(0,0),1.f,p);
    check(HasText(defusing,"正在拆除")&&HasText(defusing,"拆除剩余 3.50 秒"),"defusing state");
    check(HasText(defusing,"距离 50 米")&&!HasText(defusing,"近距离 50 米"),"far distance");

    input.remaining=2.f;
    ImDrawList late;
    DrawPanel(&late,&font,input,ImVec2(0,0),1.f,p);
    check(HasText(late,"来不及拆除")&&HasColor(late,p.danger),"late state");

    input.site=0;input.distance_m=-1.f;
    ImDrawList unknown;
    DrawPanel(&unknown,&font,input,ImVec2(0,0),1.f,p);
    check(HasText(unknown,"?")&&!HasText(unknown,"近距离 10 米"),"unknown site and distance");
    std::cout<<"WBC panel content: "<<failures<<" failures\n";
    return failures?1:0;
}
