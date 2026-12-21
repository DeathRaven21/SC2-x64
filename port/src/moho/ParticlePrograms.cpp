#include "ParticlePrograms.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {

template<std::size_t N> ParticleSheets<N> Resolve(const ParticleTexturePtr (&slots)[N]) {
    ParticleSheets<N> result;
    for (std::size_t i=0;i<N;++i) result[i]=CParticleTexture::Resolve(slots[i].get());
    return result;
}

template<std::size_t N> bool ReadySheets(const ParticleSheets<N>& sheets) {
    for (auto& sheet:sheets)
        if (sheet && !sheet->IsReady()) return false;
    return true;
}

// The first comparison tests the object pointers. If they differ the
// ordering is determined by ownership, including for aliasing pointers.
bool Less(const ParticleSheets<2>& a,const ParticleSheets<2>& b) {
    const int i=a[0]==b[0] ? 1 : 0;
    return a[i].owner_before(b[i]);
}

const char* State(int blend) {
    switch (blend) {
    case 0: return "EffectAlphaBlendState";
    case 1: return "EffectModulateInverseState";
    case 2: return "EffectModulate2xInverseState";
    case 3: return "EffectAddState";
    case 4: return "EffectPreModAlphaState";
    default: return "DefaultState";
    }
}

template<std::size_t N> void AddMaps(ShaderDefines& defs,const ParticleSheets<N>& sheets) {
    constexpr const char* names[]{"EFFECT1_MAP","EFFECT2_MAP","EFFECT3_MAP"};
    for (std::size_t i=0;i<N;++i)
        if (sheets[i]) defs.emplace_back(names[i],"1");
}

void CompilePair(ShaderBindings& shaders,const char* name,unsigned format,
                 const ParticleSheets<2>& sheets,SWorldBeam::BlendMode blend,
                 int& program,std::array<ShaderBinding,2>& bindings) {
    ShaderDefines defs;
    AddMaps(defs,sheets);
    program=shaders.GetProgram("/effects/effects.hlsl",name,defs,State(int(blend)),format,true,true);
    if (program!=-1) {
        bindings[0]=shaders.GetBinding(program,"Effect1Map","EffectWrapSampler");
        bindings[1]=shaders.GetBinding(program,"Effect2Map","EffectClampSampler");
    }
}
} // namespace

BeamProgram::BeamProgram(const SWorldBeam& b) : textures(Resolve(b.textures)),blend(b.blend) {}

bool BeamProgram::operator<(const BeamProgram& b) const {
    return blend==b.blend ? Less(textures,b.textures) : blend<b.blend;
}

bool BeamProgram::Ready() const { return ReadySheets(textures); }

void BeamProgram::Compile(ShaderBindings& shaders) {
    CompilePair(shaders,"Beam",11,textures,blend,program,bindings);
}

ParticleKey::ParticleKey(const SWorldParticle& p)
    : order(p.parameters[9]),drag(p.flags[0]),distortion(p.flags[1]),textures(Resolve(p.textures)),
      features(p.first),blend(p.blend),depth(p.z) {}

ParticleKey& ParticleKey::operator=(const ParticleKey& b) {
    order=gpg::LoadX87(b.order);
    drag=b.drag;
    distortion=b.distortion;
    textures=b.textures;
    features=b.features;
    blend=b.blend;
    depth=b.depth;
    return *this;
}

bool ParticleKey::operator<(const ParticleKey& b) const {
    if (order!=b.order) return order<b.order;
    if (drag!=b.drag) return drag<b.drag;
    if (distortion!=b.distortion) return distortion<b.distortion;
    if (blend!=b.blend) return blend<b.blend;
    if (depth!=b.depth) return depth<b.depth;
    for (std::size_t i=0;i<textures.size();++i)
        if (textures[i]!=b.textures[i]) return textures[i].owner_before(b.textures[i]);
    return features<b.features;
}

bool ParticleKey::operator==(const ParticleKey& b) const {
    return order==b.order && drag==b.drag && distortion==b.distortion && blend==b.blend &&
           depth==b.depth && textures==b.textures && features==b.features;
}

TrailKey::TrailKey(const WorldTrail& t)
    : order(gpg::LoadX87(t.order)),textures(Resolve(t.textures)),blend(t.blend) {}

TrailKey& TrailKey::operator=(const TrailKey& b) {
    order=gpg::LoadX87(b.order);
    textures=b.textures;
    blend=b.blend;
    return *this;
}

bool TrailKey::operator<(const TrailKey& b) const {
    if (order!=b.order) return order<b.order;
    return blend==b.blend ? Less(textures,b.textures) : blend<b.blend;
}

bool TrailKey::operator==(const TrailKey& b) const {
    return order==b.order && blend==b.blend && textures==b.textures;
}

ParticleProgram::ParticleProgram(ShaderBindings& shaders,const SWorldParticle& p) : key(p) {
    ShaderDefines defs;
    constexpr const char* names[]{"ANIM","ALIGN","FLAT","NO_MOVEMENT"};
    for (int i=0;i<4;++i)
        if (key.features&(1<<i)) defs.emplace_back(names[i],"1");
    if (key.drag) defs.emplace_back("DRAG","1");
    if (key.distortion) defs.emplace_back("DISTORTION","1");
    AddMaps(defs,key.textures);
    int blend=int(key.blend);
    if (blend==5) {
        defs.emplace_back("REFRACT","1");
        blend=0;
    }
    program=shaders.GetProgram("/effects/effects.hlsl","Particle",defs,State(blend),9,true,true);
    if (program!=-1) {
        bindings[0]=shaders.GetBinding(program,"Effect1Map","EffectSampler");
        bindings[1]=shaders.GetBinding(program,"Effect2Map","EffectClampSampler");
        bindings[2]=shaders.GetBinding(program,"Effect3Map","EffectWrapSampler");
        bindings[3]=shaders.GetBinding(program,"RefractionMap","ScreenSampler");
    }
}

bool ParticleProgram::Ready() const { return ReadySheets(key.textures); }

TrailProgram::TrailProgram(ShaderBindings& shaders,const WorldTrail& t) : key(t) {
    CompilePair(shaders,"Trail",10,key.textures,key.blend,program,bindings);
}

bool TrailProgram::Ready() const { return ReadySheets(key.textures); }

} // namespace Moho
