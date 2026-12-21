#include "ShaderPrograms.h"
#include "gpg/Renderer.h"
#include "gpg/PipelineState.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
bool Same(const std::string& a,const std::string& b) {
    return _stricmp(a.c_str(),b.c_str())==0;
}
bool Enabled(const ShaderStates* list,unsigned state) {
    if (list) for (const auto& e:*list) if (e.state==state) return e.value!=0;
    return false;
}
bool HasAlphaTest(const ShaderDefines& defs) {
    for (const auto& d:defs) if (Same(d.first,"ALPHA_TEST")) return true;
    return false;
}
void Apply(ID3DXEffectStateManager& manager,const ShaderStates* list) {
    if (list) for (const auto& e:*list)
        manager.SetRenderState(D3DRENDERSTATETYPE(e.state),e.value);
}
} // namespace

ShaderPrograms::~ShaderPrograms() {
    // Tables can refer to the bytecode. Dispose them before the owning
    // variants and release D3D objects in the sequence used at 0x464050.
    for (auto& c:mConstants.entries) c.reset();
    mConstants.vertex.clear();
    mConstants.pixel.clear();
    mPrograms.clear();
    for (auto& v:mVariants) {
        v.vertex.reset();
        v.vertexCode.reset();
        v.pixel.reset();
        v.pixelCode.reset();
    }
}

ID3DXEffectStateManager* ShaderPrograms::Manager() const {
    auto* renderer=dynamic_cast<gpg::gal::Renderer*>(gpg::gal::Device::GetInstance());
    if (!renderer) return nullptr;
    auto state=renderer->GetPipelineState();
    auto* d3d=dynamic_cast<gpg::gal::PipelineStateD3D9*>(state.get());
    return d3d ? d3d->StateManager() : nullptr;
}

void ShaderPrograms::Layout::Clear() {
    // Preserve vectors borrowed by GetBinding, including missing names.
    for (auto& entry:vertexSamplers) entry.second.clear();
    for (auto& entry:pixelSamplers) entry.second.clear();
}
void ShaderPrograms::Layout::Update(const Layout& source) {
    for (const auto& entry:source.vertexSamplers) vertexSamplers[entry.first]=entry.second;
    for (const auto& entry:source.pixelSamplers) pixelSamplers[entry.first]=entry.second;
}
bool ShaderPrograms::Source::Matches(const std::string& file,const std::string& name,
                                      const ShaderDefines& requested) const {
    if (!Same(path,file) || !Same(technique,name) || defines.size()!=requested.size()) return false;
    // Each request independently scans the stored pairs. A duplicate can
    // match the same entry twice in the original.
    for (const auto& d:requested) {
        auto matches=[&](const auto& v) { return Same(d.first,v.first) && Same(d.second,v.second); };
        if (std::none_of(defines.begin(),defines.end(),matches)) return false;
    }
    return true;
}
const ShaderStates* ShaderPrograms::RenderStates(const std::string& name) const {
    auto i=mPresets.renderStates.find(name);
    return i==mPresets.renderStates.end() ? nullptr : &i->second;
}

int ShaderPrograms::GetProgram(const std::string& path,const std::string& technique,
                               const ShaderDefines& defs,const std::string& state,
                               unsigned flags,bool option,bool useGlobals) {
    int reuse=-1;
    for (size_t i=0;i<mPrograms.size();++i) {
        const auto& p=mPrograms[i];
        if (p.useGlobals!=useGlobals || !p.Matches(path,technique,defs)) continue;
        reuse=p.variant;
        if (Same(p.state,state)) return int(i);
    }
    Program p;
    p.path=path;
    p.technique=technique;
    p.defines=defs;
    p.flags=flags;
    p.option=option;
    p.useGlobals=useGlobals;
    p.state=state;
    p.variant=reuse;
    p.render=RenderStates(state);
    if (reuse!=-1) p.layout.Update(mVariants[reuse].layout);
    else if (!Resolve(p)) return -1;
    mPrograms.push_back(std::move(p));
    return int(mPrograms.size()-1);
}

bool ShaderPrograms::Resolve(Program& p) {
    auto defs=p.defines;
    if (p.useGlobals) for (const auto& [key,entry]:mGlobals) {
        for (const auto& name:entry.techniques) {
            if (!Same(p.technique,name)) continue;
            defs.emplace_back(key,entry.value);
            break;
        }
    }
    for (size_t i=0;i<mVariants.size();++i) {
        auto& v=mVariants[i];
        if (!v.Matches(p.path,p.technique,defs)) continue;
        if (v.vertexCode && !v.vertex && v.pixelCode && !v.pixel) Activate(v);
        p.variant=int(i);
        p.layout.Update(v.layout);
        return true;
    }
    Variant v;
    v.path=p.path;
    v.technique=p.technique;
    v.defines=std::move(defs);
    v.flags=p.flags;
    v.option=p.option;
    if (!Compile(v,false)) {
        p.variant=-1;
        return false;
    }
    mVariants.push_back(std::move(v));
    p.variant=int(mVariants.size()-1);
    p.layout.Update(mVariants.back().layout);
    return true;
}

ShaderBinding ShaderPrograms::GetBinding(int index,const std::string& name,
                                        const std::string& sampler) {
    static const Stages empty;
    if (size_t(index)>=mPrograms.size()) return {&empty,nullptr};
    auto& list=mPrograms[index].layout.pixelSamplers[name];
    auto i=mPresets.samplers.find(sampler);
    return {&list,i==mPresets.samplers.end() ? nullptr : &i->second};
}
void ShaderPrograms::Recompile() {
    if (auto* manager=Manager()) {
        manager->SetVertexShader(nullptr);
        manager->SetPixelShader(nullptr);
    }
    for (auto& p:mPrograms) {
        p.layout.Clear();
        Resolve(p);
    }
}
void ShaderPrograms::SetProgram(int index) {
    if (size_t(index)>=mPrograms.size()) return;
    auto& p=mPrograms[index];
    if (size_t(p.variant)>=mVariants.size()) return;
    auto* manager=Manager();
    if (!manager) return;
    auto& v=mVariants[p.variant];
    if (v.vertex && v.pixel) {
        manager->SetVertexShader(v.vertex.get());
        manager->SetPixelShader(v.pixel.get());
    }
    Apply(*manager,p.render);
    Apply(*manager,mOverride);
}
void ShaderPrograms::SetSampler(uint32_t stage,const ShaderStates* states) {
    if (!states) return;
    if (auto* manager=Manager()) for (const auto& e:*states)
        manager->SetSamplerState(stage,D3DSAMPLERSTATETYPE(e.state),e.value);
}
void ShaderPrograms::SetMipLevels(uint32_t stage,uint32_t maxLevel,float bias) {
    if (auto* manager=Manager()) {
        manager->SetSamplerState(stage,D3DSAMP_MAXMIPLEVEL,maxLevel);
        // x86 stores the low word of an x87 truncate-to-int64. The integer
        // indefinite result on overflow or NaN has all low 32 bits clear.
        auto x=bias>=-0x1p63f && bias<0x1p63f ? uint32_t(int64_t(bias)) : 0u;
        manager->SetSamplerState(stage,D3DSAMP_MIPMAPLODBIAS,x);
    }
}
void ShaderPrograms::ApplyRenderStates(const ShaderStates& states) {
    if (auto* manager=Manager()) Apply(*manager,&states);
}
bool ShaderPrograms::AlphaBlend(int index) const {
    return size_t(index)<mPrograms.size() && Enabled(mPrograms[index].render,D3DRS_ALPHABLENDENABLE);
}
bool ShaderPrograms::AlphaBlend(const std::string& state) const {
    return Enabled(RenderStates(state),D3DRS_ALPHABLENDENABLE);
}
bool ShaderPrograms::AlphaTest(int index) const {
    if (size_t(index)>=mPrograms.size()) return false;
    const auto& p=mPrograms[index];
    return HasAlphaTest(p.defines) || Enabled(p.render,D3DRS_ALPHATESTENABLE);
}
bool ShaderPrograms::AlphaTest(const ShaderDefines& defs,const std::string& state) const {
    return HasAlphaTest(defs) || Enabled(RenderStates(state),D3DRS_ALPHATESTENABLE);
}
bool ShaderPrograms::SetGlobalDefine(const std::string& key,const std::string& value,
                                    const std::vector<std::string>& techniques) {
    auto [i,inserted]=mGlobals.try_emplace(key);
    auto& entry=i->second;
    // Equality at 0x4618f2 only checks the number of technique names.
    if (!inserted && Same(entry.value,value) && entry.techniques.size()==techniques.size())
        return false;
    entry.value=value;
    entry.techniques=techniques;
    return true;
}
void ShaderPrograms::SetAnisotropicFiltering(unsigned level) {
    D3DCAPS9 caps{};
    if (auto* d=Device()) d->GetDeviceCaps(&caps);
    level=std::max(1u,std::min(level,unsigned(caps.MaxAnisotropy)));
    for (auto& item:mPresets.samplers) {
        bool found=false;
        for (auto& e:item.second) {
            if ((e.state==D3DSAMP_MAGFILTER || e.state==D3DSAMP_MINFILTER)
                && e.extra==D3DTEXF_ANISOTROPIC) {
                e.value=level==1 ? D3DTEXF_LINEAR : D3DTEXF_ANISOTROPIC;
                found=true;
            } else if (e.state==D3DSAMP_MAXANISOTROPY && found) {
                e.value=level;
                break;
            }
        }
    }
}
} // namespace Moho
