#pragma once
#include "RangeRenderer.h"
#include "RangeRings.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/RenderTargets.h"
#include <algorithm>
#include <cstring>

namespace Moho {
// The GAL renderer handles the instanced geometry. The Moho device owns
// the default depth surface and the full-screen compositing quad.
template<class Renderer,class Device,class Constants>
struct RangeGraphics {
    RangeRenderer& range;
    Renderer& renderer;
    Device& device;
    ShaderBindings& shaders;
    Constants& constants;

    void Draw(const gpg::Vector4& color,const RangeRings& rings,bool cutout) {   // 0x9f25c0
        if (rings.values.empty()) return;
        renderer.GetPipelineState()->ClearTextures();
        unsigned layer=range.pass&1u;
        renderer.SetOutput({range.targets[layer],device.DefaultDepth()->GetDepth(),~0u,~0u});
        renderer.Clear(true,false,false,0,1.f,0);
        constants.GlobalColor({color.x,color.y,color.z,1.f});
        renderer.SetLayout(range.format);
        renderer.SetIndexBuffer(range.indices);
        if (range.featherOut!=-1) shaders.SetProgram(range.featherOut);
        Instances(rings);
        if (range.featherIn!=-1) shaders.SetProgram(range.featherIn);
        if (cutout) Instances(rings);
        if (range.pass) {
            if (range.blend!=-1) shaders.SetProgram(range.blend);
            if (range.sourceMap.stages) {
                for (auto stage:*range.sourceMap.stages) {
                    range.targets[1-layer]->Bind(stage);
                    shaders.SetSampler(stage,range.sourceMap.sampler);
                }
            }
            range.quad.Draw(device);
        }
        ++range.pass;
    }
private:
    void Instances(const RangeRings& rings) {
        static_assert(sizeof(RangeRing)==16);
        const unsigned total=unsigned(rings.values.size());
        for (unsigned first=0;first<total;first+=100) {
            unsigned count=(std::min)(100u,total-first);
            unsigned bytes=count*sizeof(RangeRing);
            auto& stream=range.instances[range.nextInstance];
            auto* p=stream->Lock(0,bytes,gpg::gal::VertexBuffer::Discard);
            if (!p) continue;
            std::memcpy(p,rings.values.data()+first,bytes);
            stream->Unlock();
            renderer.SetVertexBuffer(0,range.geometry,count,0);
            renderer.SetVertexBuffer(1,stream,1,0);
            renderer.DrawIndexed({4,range.vertexCount,range.indexCount,0,0});
            range.nextInstance=(range.nextInstance+1)%range.instances.size();
        }
    }
};
} // namespace Moho