#include "PrimPrograms.h"

namespace Moho {

// 0x438b50 builds these descriptions eagerly. Programs and the four texture
// bindings are resolved only when a technique is first selected.
PrimPrograms::PrimPrograms(ShaderBindings& shaders) : mShaders(shaders) {
    const auto add=[this](const char* name,const char* state,const char* sampler,
                          const char* define=nullptr) {
        auto& tech=mTechniques[name];
        tech.state=std::string("PrimBatcher")+state+"State";
        tech.sampler=std::string("PrimBatcher")+sampler+"Sampler";
        if (define) tech.defines.emplace_back(define,"1");                         // 0x438a60
    };
    add("TAlphaBlendLinearSample",           "AlphaRGB",        "Linear");
    add("TAlphaBlendLinearSampleNoDepth",    "AlphaRGBNoDepth", "Linear");
    add("TAlphaBlendLinearSampleNoDepthWrap","AlphaRGBNoDepth", "Wrap");
    add("TCommand",                          "Command",         "UWrap");
    add("TCommandGlow",                      "CommandGlow",     "Linear","GLOW");
    add("TCommandOther",                     "CommandOther",    "UWrap");
    add("TCursor",                           "Cursor",          "Point", "SELECTION");
    add("TLifeBar",                          "AlphaRGBNoDepth", "Point", "LIFEBAR");
    add("TMinimapFog",                       "MinimapFogIntel", "Linear","MINIMAP_FOG");
    add("TMinimapIntel",                     "MinimapFogIntel", "Linear");
    add("TRed",                              "RGBNoDepth",      "Wrap",  "RED");
    add("TResourceIcon",                     "AlphaARGBNoDepth","Point", "RESOURCE");
    add("TSelectionBracket",                 "SelectionBracket","Point", "SELECTION");
    add("TStrategicFormationIcon",           "AlphaRGBNoDepth", "Point", "STRATEGIC");
    add("TStrategicIcon",                    "AlphaRGBNoDepth", "Point", "STRATEGIC");
    add("TYUVMovie",                         "AlphaRGBNoDepth", "Movie", "MOVIE");
    add("TYellow",                           "RGBNoDepth",      "Wrap",  "YELLOW");
}

void PrimPrograms::Select(const char* name) {                                     // 0x43a590
    const auto found=mTechniques.find(name);
    if (found!=mTechniques.end()) {
        auto& tech=found->second;
        if (tech.program==-1) {
            tech.program=mShaders.GetProgram("/effects/primbatcher.hlsl","PrimBatcher",
                                             tech.defines,tech.state,2,true,true);
            if (tech.program!=-1) {
                constexpr const char* names[]{"BatcherMap","YMap","UMap","VMap"};
                for (unsigned i=0;i<tech.bindings.size();++i)
                    tech.bindings[i]=mShaders.GetBinding(tech.program,names[i],tech.sampler);
            }
        }
        mProgram=tech.program;
        mBindings=tech.bindings;
    }
    // Unknown techniques change the name while retaining the last bindings.
    mName=name;
}

} // namespace Moho
