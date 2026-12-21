#include "TerrainSurface.h"
#include <cstring>

namespace Moho {
void TerrainPass::Compile(ShaderBindings& library,const TerrainMaterial& material,
                          const ShaderDefines& defines,const std::string& state,
                          bool option,bool globals) {
    program=library.GetProgram(material.effect,material.technique,defines,state,5,option,globals);
    if (program==-1) return;
    static constexpr const char* maps[][2]={
        {"Diffuse1Map","AnisotropicSampler"}, {"Diffuse2Map","AnisotropicSampler"},
        {"Normal1Map","AnisotropicSampler"}, {"Normal2Map","AnisotropicSampler"},
        {"Normal3Map","AnisotropicSampler"}, {"Normal4Map","AnisotropicSampler"},
        {"Mask1Map","DefaultSampler"}, {"Mask2Map","DefaultSampler"},
        {"RampMap","RampSampler"}, {"DetailNormalsMap","DefaultSampler"},
        {"RNMSlice0Map","RampSampler"}, {"RNMSlice1Map","RampSampler"},
        {"RNMSlice2Map","RampSampler"}, {"EnvironmentMap","DefaultSampler"},
        {"LightRampMap","RampSampler"}, {"DecalDiffuseMap","ScreenSampler"},
        {"DecalNormalMap","ScreenSampler"}, {"ShadowMap","ShadowSampler"},
        {"DepthMap","ScreenSampler"}, {"RefractionMap","ScreenSampler"},
        {"ReflectionMap","BloomSampler"}, {"FogIntelMap","FogIntelSampler"}
    };
    static_assert(std::size(maps)==Count);
    for (unsigned i=0;i<Count;++i)
        bindings[i]=library.GetBinding(program,maps[i][0],maps[i][1]);
}

bool TerrainSurface::Load(const TerrainMaterial& material,ID3DDeviceResources& resources) {
    defines=material.defines;
    if (defines.empty()) {
        for (auto* name:{"AMBIENT_LIGHTING","DIFFUSE_LIGHTING","SPECULAR_LIGHTING","FOG","DYNAMIC_SHADOWS"})
            defines.emplace_back(name,"1");
        if (material.water) {
            defines.emplace_back("REFLECT","1");
            defines.emplace_back("CHROMATIC_DISPERSION","1");
        }
    }
    static constexpr const char* macros[]{
        "DIFFUSE1_MAP","DIFFUSE2_MAP","NORMAL1_MAP","NORMAL2_MAP","NORMAL3_MAP",
        "NORMAL4_MAP","MASK1_MAP","MASK2_MAP","RAMP_MAP","DETAILNORMALS_MAP"
    };
    for (auto& [slot,path]:material.TextureRequests()) {
        auto& texture=textures[slot];
        texture=resources.LoadTexture(path.c_str(),nullptr,true);
        if (!texture) return false;
        // The three RNM requests are issued before any of their uploads.
        if (slot==TerrainPass::RNMSlice0 || slot==TerrainPass::RNMSlice1) continue;
        if (slot==TerrainPass::RNMSlice2) {
            textures[TerrainPass::RNMSlice0]->GetTexture();
            textures[TerrainPass::RNMSlice1]->GetTexture();
        }
        texture->GetTexture();
        if (slot<std::size(macros)) defines.emplace_back(macros[slot],"1");
    }
    return true;
}

void TerrainSurface::Color(const TerrainMaterial& m,ShaderBindings& library,bool transparent) {
    blend=transparent;
    if (blend) defines.emplace_back("ALPHA_BLEND","1");
    base.Compile(library,m,defines,m.state,true,true);
    defines.emplace_back("DECALS","1");
    decals.Compile(library,m,defines,m.state,true,true);
}

void TerrainSurface::Depth(const TerrainMaterial& m,ShaderBindings& library,bool test) {
    alphaTest=test;
    auto macros=defines;
    macros.emplace_back("DYNAMIC_LIGHT","1");
    light.Compile(library,m,macros,"AdditiveLightState",true,false);
    macros.clear();
    if (alphaTest) {
        std::string value;
        for (auto& d:m.defines)
            if (!_stricmp(d.first.c_str(),"ALPHA_TEST")) value=d.second;
        macros.emplace_back("ALPHA_TEST",value);
    }
    if (m.infinite) macros.emplace_back("INFINITE_DISTANCE","1");
    if (m.textures[0]) macros.emplace_back("DIFFUSE1_MAP","1");
    if (m.textures[1]) macros.emplace_back("DIFFUSE2_MAP","1");
    macros.emplace_back("Z_PASS","1");
    macros.emplace_back("DEPTH_OUT","1");
    macros.emplace_back("FOGOFWAR_OUT","1");
    visibility.Compile(library,m,macros,m.water?"FogOfWarOutState":"DepthFogOfWarOutState",true,false);
    if (m.water) return;
    macros.pop_back();
    depth.Compile(library,m,macros,"DepthOutState",true,false);
    macros.pop_back();
    z.Compile(library,m,macros,"ZPassState",alphaTest,false);
}
} // namespace Moho
