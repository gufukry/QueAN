#include "spike_draw.h"
#include "spike_icon_font.h"
#include "spike_layout.h"
#include <cstdio>
#include <vector>

static int failures=0;
static void Check(bool ok,const char* name){if(!ok){std::printf("FAIL %s\n",name);++failures;}}
int main(){
    using namespace codv::spike;
    PanelDrag drag;
    const ImVec2 saved(-1,-1),viewport(1000,700);
    Check(std::fabs(PanelScale(1)-1.f)<.00001f,"readable default card scale");
    const auto automatic=PanelPosition(saved,viewport,1.f);
    Check(automatic.x==622.f&&automatic.y==212.f,"default card beside and below the island");
    drag.Update(saved,viewport,1.f,ImVec2(650,230),true,true,false,true);
    Check(!drag.dragging,"gameplay touch cannot move panel");
    drag.Update(saved,viewport,1.f,ImVec2(650,230),true,true,true,true);
    Check(drag.dragging,"menu pointer inside panel starts drag");
    drag.Update(saved,viewport,1.f,ImVec2(550,330),true,false,true,true);
    Check(drag.position.x==522.f&&drag.position.y==312.f,"drag retains pointer offset");
    Check(drag.Update(saved,viewport,1.f,ImVec2(550,330),false,false,true,true),"release requests one save");
    const auto moved=drag.position;
    Check(!drag.Update(moved,viewport,1.f,ImVec2(550,330),false,false,true,true),"idle does not repeatedly save");
    const auto rotated=PanelPosition(ImVec2(900,600),ImVec2(500,300),1.f);
    Check(rotated.x==140.f&&rotated.y==144.f,"viewport change clamps saved panel");
    drag.Update(moved,viewport,1.f,ImVec2(550,330),true,true,true,true);
    drag.Update(moved,viewport,1.f,ImVec2(600,230),true,false,true,false);
    Check(!drag.dragging,"hidden panel cancels drag without stale input");
    for(int cycle=0;cycle<2;++cycle){
        ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;
        ImFont* text=io.Fonts->AddFontDefault();
        ImFontConfig cfg;cfg.FontDataOwnedByAtlas=false;
        static const ImWchar range[]={0xf901,0xf901,0};
        IconFont=io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(kFuzzSpikeIconFont),
                     sizeof(kFuzzSpikeIconFont),44.f,&cfg,range);
        unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        Check(IconFont&&IconFont->GetFontBaked(44.f)->FindGlyphNoFallback(0xf901),"world-marker glyph available after atlas rebuild");
        io.DisplaySize=ImVec2(1000,700);io.DeltaTime=1.f/60;
        ImGui::NewFrame();auto* dl=ImGui::GetForegroundDrawList();
        PanelInput input{};input.remaining=20;input.total=45;input.defuse_remaining=7;input.site=1;input.distance_m=100;
        const PanelPalette palette{
            IM_COL32(38,57,79,40),IM_COL32(255,255,255,255),IM_COL32(204,216,230,255),
            IM_COL32(233,239,248,255),IM_COL32(224,231,240,255),IM_COL32(38,57,79,255),
            IM_COL32(96,113,134,255),IM_COL32(88,120,165,255),
            IM_COL32(170,83,96,255),IM_COL32(147,107,50,255)};
        DrawPanel(dl,text,input,ImVec2(200,30),.7f,palette);
        Check(dl->VtxBuffer.empty(),"inactive panel emits no stale geometry");
        input.active=true;DrawPanel(dl,text,input,ImVec2(200,30),.7f,palette);
        Check(dl->VtxBuffer.Size>0,"active panel emits geometry");
        bool background=false,accent=false,track=false;
        for(const auto& v:dl->VtxBuffer){
            Check(std::isfinite(v.pos.x)&&std::isfinite(v.pos.y),"finite panel geometry");
            background|=v.col==palette.card;accent|=v.col==palette.accent;track|=v.col==palette.track;
        }
        Check(background&&accent&&track,"WBC theme card, accent and track");
        auto at=dl->VtxBuffer.Size;input.distance_m=10;DrawPanel(dl,text,input,ImVec2(200,150),.7f,palette);
        bool warning=false;for(int i=at;i<dl->VtxBuffer.Size;++i)warning|=dl->VtxBuffer[i].col==palette.warn;
        Check(warning,"known site within 35 m shows theme warning");
        input.remaining=2.f;input.defuse_remaining=7.f;
        at=dl->VtxBuffer.Size;DrawPanel(dl,text,input,ImVec2(200,270),.7f,palette);
        bool danger=false;for(int i=at;i<dl->VtxBuffer.Size;++i)danger|=dl->VtxBuffer[i].col==palette.danger;
        Check(danger,"late defuse shows theme danger");
        at=dl->VtxBuffer.Size;DrawWorldMarker(dl,text,ImVec2(100,400),true,true,false,20.12f,40);
        const int without=dl->VtxBuffer.Size-at;
        at=dl->VtxBuffer.Size;DrawWorldMarker(dl,text,ImVec2(300,400),true,true,true,20.12f,40);
        Check(dl->VtxBuffer.Size-at>without,"countdown option controls actual world timer output");
        ImGui::Render();IconFont=nullptr;ImGui::DestroyContext();
    }
    std::printf("headless WBC panel/world/reset checks: %d failures\n",failures);
    return failures?1:0;
}
