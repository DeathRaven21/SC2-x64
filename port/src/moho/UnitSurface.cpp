#include "UnitSurface.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
std::pair<std::string,std::string> UnitShaderMacro(const std::string& text) {
    auto eq=text.find('=');
    auto name=gpg::STR_ToUpper(text.substr(0,eq).c_str());
    return {gpg::STR_Trim(name.c_str()),eq==std::string::npos?"1":gpg::STR_Trim(text.c_str()+eq+1)};
}

void UnitSurface::Load(const RMeshMaterialBlueprint& m,ID3DDeviceResources& resources,
                       ResourceWatcher* watcher) {
    file=m.mShaderFile;
    technique=m.mShaderPrefix;
    state=m.mShaderState;
    setOrdinal=m.mSetOrdinal;
    if (!m.mShaderMacros.empty()) {
        // Preserve duplicate names, empty items and the last item after a
        // trailing comma. Even flags with an explicit zero select a mode.
        size_t first=0;
        for (;;) {
            auto comma=m.mShaderMacros.find(',',first);
            auto& key=defines.emplace_back(UnitShaderMacro(m.mShaderMacros.substr(first,comma-first))).first;
            if (key=="ANIM_UVR") { animateUV=true; mode=3; }
            if (key=="Z_PASS") mode=0;
            if (key=="MAX_DEPTH") mode=1;
            if (comma==std::string::npos) break;
            first=comma+1;
        }
    }
    if (mode<2) return;

    auto load=[&](Slot slot,const std::string& path,const char* name) {
        if (path.empty()) return;
        textures[slot]=resources.LoadDeferredTexture(path.c_str(),watcher,true);
        defines.emplace_back(name,"1");
    };
    load(Diffuse,m.mDiffuseName,"DIFFUSE_MAP");
    load(Effect,m.mEffectName,"EFFECT_MAP");
    load(Mask,m.mMaskName,"MASK_MAP");
    load(Normal,m.mNormalName,"NORMAL_MAP");
    load(Ramp,m.mRampName,"RAMP_MAP");
    load(Utility,m.mTeamName,"UTILITY_MAP");
    // Damage and detail are supplied at draw time. Keep their sampler names.
    samplers={m.mDiffuseSampler,m.mNormalSampler,m.mMaskSampler,m.mTeamSampler,
              m.mRampSampler,m.mDamageSampler,m.mDetailSampler,m.mEffectSampler};
}
bool UnitSurface::Ready() const {
    bool ready=true;
    // An IsReady call may resolve a deferred resource. Visit all six slots
    // even if an earlier one is still waiting.
    for (Slot slot:{Diffuse,Effect,Mask,Normal,Ramp,Utility})
        if (textures[slot] && !textures[slot]->IsReady()) ready=false;
    return ready;
}

void UnitPrograms::Bind(ShaderBindings& library,const UnitSurface& material,int program) {
    if (program==-1 || bound) return;
    static constexpr const char* names[]={
        "DiffuseMap","NormalMap","MaskMap","UtilityMap","RampMap","DamageMap","DetailMap","EffectMap",
        "EnvironmentMap","LightRampMap","PcloudUpMap","PcloudDownMap","ShadowMap","FogIntelMap"
    };
    static constexpr const char* extra[]={
        "DefaultSampler","RampSampler","PcloudSampler","PcloudSampler","ShadowSampler","FogIntelSampler"
    };
    static_assert(std::size(names)==Count && std::size(extra)+UnitSurface::Count==Count);
    for (unsigned i=0;i<Count;++i) {
        const auto& sampler=i<UnitSurface::Count?material.samplers[i]:std::string(extra[i-UnitSurface::Count]);
        bindings[i]=library.GetBinding(program,names[i],sampler);
    }
    bound=true;
}
int UnitSurface::Compile(ShaderBindings& library,unsigned pass,unsigned skinning,
                         unsigned lights,unsigned flags) const {
    ShaderDefines macros;
    std::string render=state;
    bool globals=false;
    if (pass==5) {
        macros={{"DIFFUSE_LIGHTING","1"},{"DIFFUSE_MAP","1"}};
        if (textures[Normal]) macros.emplace_back("NORMAL_MAP","1");
    } else if (pass==3 || pass==4) {
        macros.emplace_back("Z_PASS","1");
        if (alpha) macros.emplace_back("DIFFUSE_MAP","1");
        for (const auto& item:defines) {
            auto& key=item.first;
            if ((alpha && !_stricmp(key.c_str(),"ALPHA_TEST")) || !_stricmp(key.c_str(),"WIND_SWAY") ||
                !_stricmp(key.c_str(),"LEAF_SWAY"))
                macros.push_back(item);
        }
        if (pass==4) macros.emplace_back("DEPTH_OUT","1");
        else globals=true;
        render="ShadowState";
    } else {
        macros=defines;
        if (mode>=2) {
            macros.emplace_back("NUM_LIGHTS",std::to_string(lights));
            globals=true;
        }
    }
    macros.emplace_back("SKINNING",std::to_string(skinning));
    return library.GetProgram(file,technique,macros,render,flags,pass!=3 || alpha,globals);
}
} // namespace Moho