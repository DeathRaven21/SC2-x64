#pragma once
#include "brackets_fixture.h"
#include <string>

namespace paint {
using namespace brackets;
inline void Require(bool p) { if (!p) std::abort(); }
inline std::string Style(U i) {
    std::string script="calls=0; function import(path) calls=calls+1; "
                       "assert(path=='/lua/common/renderselectparams.lua'); ";
    if (i%11==0) return script+"return nil end";
    if (i%11==1) return script+"return {} end";
    script+="return {RenderSelectParams={ren_SelectionTechnique=";
    script+=i%3 ? "'SelectionAlphaBlend'," : "'TTest',";
    script+="ren_CircularSelectionBrackets=";
    script+=i%4==2 ? "true," : "false,";
    return script+"ren_SelectColor="+std::to_string((i*7817)%65535)+
        ",ren_SelectionSizeFudge="+std::to_string(i%5+1)+
        ",ren_SelectBracketRotateSpeed=.65,ren_SelectBracketSize=.25,"
        "ren_SelectionHeightFudge=.5,ren_SelectBracketMinPixelSize=2}} end";
}
inline bool Load(const char* file,U border,U missing) {
    Require(border==1);
    bool player=std::strstr(file,"_player.dds")!=nullptr;
    Require(player || std::strstr(file,"_neutral.dds"));
    std::printf("tex %s ",file);
    return !(missing&(player ? 1:2));
}
inline void Bind(bool bound) { std::printf("bind %d ",int(bound)); }
inline void Technique(const char* name) { std::printf("tech %s ",name); }
template<class Host>
int Cases(int argc,char** argv) {
    Host host;
    U index=0;
    return brackets::Run(argc,argv,[&](const Sample& t) {
        host.Paint(t,index,Style(index));
        ++index;
    });
}
} // namespace paint
