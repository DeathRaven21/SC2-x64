#pragma once
#include "float_fixture.h"
#include <cstdlib>
#include <string>

namespace selectstyle {
using U=std::uint32_t;
using floats::Print;
inline std::string Script(int i) {
    std::string code="function import(path) assert(path=='/lua/common/renderselectparams.lua'); ";
    if (i%11==0) return code+"return nil end";
    if (i%11==1) return code+"return {RenderSelectParams={ren_SelectionSizeFudge=1.85,"
        "ren_SelectionHeightFudge=.12,ren_UnitSelectionScale=.75,ren_SelectColor=-1,"
        "ren_SelectBracketMinPixelSize=3,ren_SelectBracketSize=.2,ren_CircularSelectionBrackets=false,"
        "ren_SelectBracketRotateSpeed=0,ren_HighlightScaleMultiplier=1.2,"
        "ren_RenderExtraHighlightSelection=true}} end";
    if (i%11==2) return code+"return {} end";
    if (i%11==3) return code+"return {RenderSelectParams=setmetatable({},{__index={ren_SelectColor=789}})} end";
    if (i%11==4) return code+"return {RenderSelectParams={ren_SelectionTechnique='TCursor',"
                            "ren_CircularSelectionBrackets=0,ren_SelectColor=287454020}} end";
    code+="return {RenderSelectParams={";
    const char* keys[]={"ren_SelectionSizeFudge","ren_SelectionHeightFudge","ren_UnitSelectionScale",
                        "ren_SelectColor","ren_SelectBracketMinPixelSize","ren_SelectBracketSize",
                        "ren_SelectBracketRotateSpeed","ren_HighlightScaleMultiplier"};
    for (int j=0;j<8;++j) {
        if ((i+3*j)%5==0) continue;
        code+=keys[j];
        code+="="+std::to_string((i*2477+j*17)%11001-5000)+".25,";
    }
    if (i%2) code+="ren_SelectionTechnique='TAlphaBlendLinearSampleNoDepth',";
    if (i%3) code+="ren_CircularSelectionBrackets=false,";
    code+=i%4 ? "ren_RenderExtraHighlightSelection=true" : "ren_RenderExtraHighlightSelection=false";
    return code+"}} end";
}
template<class F> int Run(int argc,char** argv,F check) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Print(U(i));
        check(Script(i));
        std::puts("");
    }
    return 0;
}
} // namespace selectstyle