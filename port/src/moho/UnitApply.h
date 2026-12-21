#pragma once
#include "UnitSurface.h"
#include "gpg/Texture.h"
#include "gpg/RenderTargets.h"
#include "gpg/PipelineState.h"
#include <algorithm>

namespace Moho::draw {
struct UnitInputs {
    gpg::gal::RenderTarget* shadow=nullptr;
    gpg::gal::DepthStencilTarget* shadowDepth=nullptr;
    gpg::gal::RenderTarget* fogIntel=nullptr;
    bool depth=false;
};

// 0x9dca90. Each light-count group caches programs by skinning weight count.
// Sampler stages are resolved against its first successful variant.
template<class Render>
bool ApplyUnit(Render& renderer,ShaderBindings& library,UnitSurface& material,
               unsigned lights,int skinning,unsigned flags,const UnitInputs& inputs) {
    using Pass=UnitPrograms;
    if (skinning>4) return false;
    auto index=inputs.depth?(inputs.fogIntel?4u:3u):std::min(lights,2u);
    unsigned weights=skinning>0?unsigned(skinning):0u;
    auto& pass=material.passes[index];
    auto& program=pass.programs[weights];
    if (program==-1) program=material.Compile(library,index,weights,lights,flags);
    if (program==-1) return false;
    pass.Bind(library,material,program);
    library.SetProgram(program);

    for (unsigned i=0;i<Pass::Count;++i) {
        const auto& b=pass.bindings[i];
        if (!b.stages) continue;
        for (auto stage:*b.stages) {
            // Diffuse sets its sampler before binding. All remaining slots
            // apply the sampler after the bind or the explicit clear.
            if (i==Pass::Diffuse) library.SetSampler(stage,b.sampler);
            bool bound=false;
            if (i<Pass::Shadow) {
                const auto& sheet=i<UnitSurface::Count?material.textures[i]:
                                  material.lighting[i-UnitSurface::Count];
                auto texture=sheet?sheet->GetTexture():nullptr;
                if (texture) { texture->Bind(stage);bound=true; }
            } else if (i==Pass::Shadow && inputs.shadowDepth) {
                inputs.shadowDepth->Bind(stage);
                bound=true;
            } else {
                auto* target=i==Pass::Shadow?inputs.shadow:inputs.fogIntel;
                if (target) { target->Bind(stage);bound=true; }
            }
            if (!bound) renderer.GetPipelineState()->ClearTexture(stage);
            if (i!=Pass::Diffuse) library.SetSampler(stage,b.sampler);
        }
    }
    return true;
}
} // namespace Moho::draw