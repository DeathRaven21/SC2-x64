#include "ParticleDraw.h"
#include "ParticleServices.h"
#include "ParticleCommands.h"
#include "gpg/PipelineState.h"
#include "gpg/RenderTargets.h"
#include "gpg/Texture.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace gal=gpg::gal;
namespace {

template<std::size_t N,std::size_t M>
void Bind(ShaderBindings& shaders,gal::Renderer& renderer,int program,
          const std::array<ShaderBinding,N>& bindings,const ParticleSheets<M>& sheets) {
    static_assert(N>=M);
    if (program!=-1) shaders.SetProgram(program);
    for (std::size_t i=0;i<M;++i) {
        auto binding=bindings[i];
        if (!binding.stages) continue;
        for (auto stage:*binding.stages) {
            auto texture=sheets[i] ? sheets[i]->GetTexture() : nullptr;
            if (texture) texture->Bind(stage);
            else if (auto state=renderer.GetPipelineState()) state->ClearTexture(stage);
            texture.reset();
            shaders.SetSampler(stage,binding.sampler);
        }
    }
}

SWorldBeam CopyBeam(const SWorldBeam& b) {                                       // 0x4c9df0
    using gpg::LoadX87;
    SWorldBeam out;
    for (int i=0;i<2;++i) {
        out.start[i]=VTransform::Load(b.start[i]);
        out.end[i]=VTransform::Load(b.end[i]);
        auto v=b.offset[i];
        out.offset[i]={LoadX87(v.x),LoadX87(v.y),LoadX87(v.z)};
        out.color[i]=draw::LoadVector(b.color[i]);
        out.textures[i]=b.textures[i];
        out.textureParameters[i]=LoadX87(b.textureParameters[i]);
    }
    out.rate=LoadX87(b.rate);
    out.width=LoadX87(b.width);
    out.textureRepeat=LoadX87(b.textureRepeat);
    out.blend=b.blend;
    out.separateEnd=b.separateEnd;
    return out;
}

} // namespace

void Activate(ShaderBindings& shaders,gal::Renderer& renderer,const ParticleProgram& p) {
    Bind(shaders,renderer,p.program,p.bindings,p.key.textures);
}

void Activate(ShaderBindings& shaders,gal::Renderer& renderer,const TrailProgram& p) {
    Bind(shaders,renderer,p.program,p.bindings,p.key.textures);
}

void BindRefraction(ShaderBindings& shaders,gal::Renderer& renderer,const ParticleProgram& p,
                    ID3DRenderTarget* target) {
    auto binding=p.bindings[3];
    if (!binding.stages) return;
    for (auto stage:*binding.stages) {
        auto color=target ? target->GetTarget() : nullptr;
        if (color) color->Bind(stage);
        else if (auto state=renderer.GetPipelineState()) state->ClearTexture(stage);
        color.reset();
        shaders.SetSampler(stage,binding.sampler);
    }
}

void BeamQueue::Add(const SWorldBeam& beam) {
    if (!ParticleCommands::beams) return;
    BeamProgram key(beam);
    auto it=mGroups.find(key);
    if (it==mGroups.end()) {
        auto* shaders=ParticleServices::Shaders();
        if (!shaders) return;
        key.Compile(*shaders);
        it=mGroups.try_emplace(std::move(key)).first;
    }
    it->second.push_back(CopyBeam(beam));
}

void BeamQueue::Draw(float time) {
    constexpr std::uint32_t capacity=1000;
    auto& device=CD3DDevice::Get();
    auto* renderer=device.GetRenderer();
    auto* shaders=ParticleServices::Shaders();
    auto* resources=ParticleServices::Resources();
    if (!renderer || !shaders || !resources) return;
    if (!mFormat) mFormat=resources->GetVertexFormat(11);
    if (!mFormat) return;
    if (!mVertices) mVertices.reset(resources->CreateVertexSheet(1,capacity,mFormat)); // 0x4bdd80
    if (!mVertices) return;
    for (auto& [key,group]:mGroups) {
        std::vector<BeamVertex> vertices;
        vertices.reserve(group.size()*4);
        for (auto& beam:group) AppendBeam(beam,time,vertices);
        if (vertices.empty() || !key.Ready()) continue;
        Bind(*shaders,*renderer,key.program,key.bindings,key.textures);
        for (std::size_t first=0;first<vertices.size();first+=capacity) {
            const auto count=std::uint32_t(std::min<std::size_t>(capacity,vertices.size()-first));
            auto* stream=mVertices->GetStream(0);
            if (!stream) return;
            auto* dest=stream->Lock(0,count,false,true);
            if (!dest) return;
            std::memcpy(dest,vertices.data()+first,count*sizeof(BeamVertex));
            mVertices->GetStream(0)->Unlock();
            auto* indices=ParticleServices::Quads().Indices(*resources);
            if (!indices) return;
            device.Bind(*mVertices,*indices);
            renderer->DrawIndexed({4,count,count/4*6,0,0});
            ParticleServices::Submit(&SceneEffectCounts::beamQuads,count/4);
            device.Unbind();
        }
    }
}

} // namespace Moho
