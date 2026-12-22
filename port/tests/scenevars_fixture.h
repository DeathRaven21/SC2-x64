#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace scenevars {
using Value=std::uint32_t;
struct Variable {
    enum Type { Boolean,Integer,Word,Number,Text };
    const char* name;
    Type type;
};
inline constexpr Variable variables[]{
    {"range_RenderSelected",Variable::Boolean},
    {"range_RenderHighlighted",Variable::Boolean},
    {"range_RenderBuild",Variable::Boolean},
    {"range_Fill",Variable::Boolean},
    {"range_InnerThicknessCoeff",Variable::Number},
    {"range_OuterThicknessCoeff",Variable::Number},
    {"ren_BandwidthDisplaySeconds",Variable::Number},
    {"ren_BandwidthDisplayKernel",Variable::Number},
    {"ren_ColorCorrect",Variable::Boolean},
    {"ren_BloomStar",Variable::Boolean},
    {"ren_RenderNothing",Variable::Boolean},
    {"ren_Oblivion",Variable::Boolean},
    {"ren_Ui",Variable::Boolean},
    {"ren_Fx",Variable::Boolean},
    {"ren_ShowWireframe",Variable::Boolean},
    {"ren_PlayableBoundary",Variable::Boolean},
    {"ren_Ranges",Variable::Boolean},
    {"fog_DistanceFog",Variable::Boolean},
    {"ren_Bloom",Variable::Boolean},
    {"ren_DepthOfField",Variable::Boolean},
    {"ren_OnlyFirstView",Variable::Boolean},
    {"ren_TerrainMips",Variable::Boolean},
    {"ren_TerrainNormals",Variable::Boolean},
    {"ren_TerrainDynamicLights",Variable::Boolean},
    {"ren_TerrainDynamicDecals",Variable::Boolean},
    {"ren_Terrain",Variable::Boolean},
    {"ren_UnitMips",Variable::Boolean},
    {"ren_UnitNormals",Variable::Boolean},
    {"ren_UnitLODs",Variable::Boolean},
    {"ren_DebugShadowColor",Variable::Boolean},
    {"ren_ShadowColor",Variable::Word},
    {"ren_ResolveSceneDepth",Variable::Boolean},
    {"ren_Water",Variable::Boolean},
    {"ren_ClearColor",Variable::Word},
    {"ren_SkyDome",Variable::Boolean},
    {"ren_FogOfWar",Variable::Boolean},
    {"ren_FogOfWarFeather",Variable::Number},
    {"ren_FogOfWarShrink",Variable::Number},
    {"ren_IntelFeather",Variable::Number},
    {"ren_IntelNearZoomAmount",Variable::Number},
    {"ren_IntelFarZoomAmount",Variable::Number},
    {"ren_ShowBoneNames",Variable::Boolean},
    {"ren_HideSecondary",Variable::Boolean},
    {"UI_MouseAutoFocus",Variable::Boolean},
    {"UI_ShowControlUnderMouse",Variable::Boolean},
    {"ed_EnableHook",Variable::Boolean},
    {"ren_ShowAnimInfo",Variable::Boolean},
    {"ren_ShowUserThreadAnimInfo",Variable::Boolean},
    {"ren_ShowSoundInfo",Variable::Boolean},
    {"ren_ShowBoneBounds",Variable::Boolean},
    {"ren_ShowEntityRoot",Variable::Boolean},
    {"screen_SnapRows",Variable::Integer},
    {"screen_SnapCols",Variable::Integer},
    {"screen_Snap",Variable::Boolean},
    {"ren_ShowFrameTime",Variable::Boolean},
    {"ren_ShowFrameTimes",Variable::Boolean},
    {"ren_FrameTimeSeconds",Variable::Number},
    {"ren_ShowNetworkStats",Variable::Boolean},
    {"ren_ShowBandwidthUsage",Variable::Boolean},
    {"fog_OffsetMultiplier",Variable::Number},
    {"ren_SelectionSizeFudge",Variable::Number},
    {"ren_SelectionHeightFudge",Variable::Number},
    {"ren_UnitSelectionScale",Variable::Number},
    {"ren_SelectBracketMinPixelSize",Variable::Number},
    {"ren_SelectBracketSize",Variable::Number},
    {"ren_SelectColor",Variable::Word},
    {"ren_SelectBrackets",Variable::Boolean},
    {"ren_CircularSelectionBrackets",Variable::Boolean},
    {"ren_SelectBracketRotateSpeed",Variable::Number},
    {"ren_SelectionTechnique",Variable::Text},
    {"ren_HighlightScaleMultiplier",Variable::Number},
    {"ren_RenderExtraHighlightSelection",Variable::Boolean},
    {"ren_ShadowFitPercent",Variable::Number},
    {"ren_ShadowUseClippingBox",Variable::Boolean},
};
template<class Host> int Run(int argc,char** argv) {
    unsigned count=argc>1?std::atoi(argv[1]):512;
    Host host;
    for (auto& v:variables) host.Describe(v.name);
    for (auto* arg:{"/other","/MOUSEAUTOFOCUS","/mouseautofocus","mouseautofocus"}) {
        const char* args[]{"game","/unrelated",arg};
        host.Configure(3,args);
        host.Report();
    }
    unsigned seed=0x1088d60;
    constexpr auto n=sizeof variables/sizeof *variables;
    for (unsigned i=0;i<count;++i) {
        const auto& var=variables[i%n];
        seed=1664525*seed+1013904223;
        char text[128];
        switch (var.type) {
        case Variable::Boolean: {
            const char* value[]{"on","off","true","false","tog","= 1","= 0","1","0"};
            std::snprintf(text,sizeof text,"%s %s",var.name,value[(seed>>16)%9]);
            break;
        }
        case Variable::Integer:std::snprintf(text,sizeof text,"%s %d",var.name,int(seed%15)-4);break;
        case Variable::Word:std::snprintf(text,sizeof text,"%s 0x%08x",var.name,seed);break;
        case Variable::Text:
            std::snprintf(text,sizeof text,"%s %s%u",var.name,
                          seed&0x10000?"Alpha":"TSelectionOverlayTechnique",seed%1000);
            break;
        case Variable::Number:std::snprintf(text,sizeof text,"%s %d.125",var.name,int(seed%23)-7);break;
        }
        host.Execute(text);
        host.Report();
    }
    return 0;
}
} // namespace scenevars
