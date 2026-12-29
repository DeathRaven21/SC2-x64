#include "SceneEffects.h"
#include "SimFrame.h"
#include "gpg/PipelineState.h"
#include "gpg/RenderTargets.h"

namespace Moho::draw {
namespace gal=gpg::gal;

void EffectView::Apply(const SimFrame& frame,IWorldParticles& world) {
    tick=frame.mTick;
    // A completed tick retires the previous beams before new endpoints arrive.
    // An empty update can still advance this sequence.
    if (frame.mTickComplete) world.SkipFrame();
    if (frame.mWorldParticles) world.AddAll(*frame.mWorldParticles);
}

gal::Viewport EffectView::Viewport(const Camera* camera,unsigned w,unsigned h) {
    if (!camera) return {0,0,w,h,0,1};
    auto truncate=[](float x) {
        return x>=-0x1p31f && x<0x1p31f ? unsigned(int(x)) : 0x80000000u;
    };
    return {truncate(camera->origin.x),truncate(camera->origin.y),
            truncate(camera->size.x),truncate(camera->size.y),0,1};
}

SceneEffects::SceneEffects(gal::Renderer& r,D3DShaderLibrary& shaders,D3DDeviceServices& pool)
    : renderer(r),library(shaders),resources(pool),world(*this) {
    good=gal::Device::GetInstance()==&renderer;
}

bool SceneEffects::RestoreStreams() const {
    // Dynamic pages can still have live effects after the device has
    // discarded their buffers. Restore the same offsets and lifetimes.
    auto restore=[](const auto& groups) {
        for (const auto& entry:groups)
            for (const auto& page:entry.second->Pages())
                if (!page.Restore()) return false;
        return true;
    };
    return restore(world.mParticles) && restore(world.mRefraction) && restore(world.mTrails);
}

bool SceneEffects::Ready() const {
    auto ready=[](const auto& groups) {
        for (auto& [key,batch]:groups)
            for (auto& sheet:key.textures) if (sheet && !sheet->IsReady()) return false;
        return true;
    };
    return good && ready(world.mParticles) && ready(world.mTrails) &&
           ready(world.mRefraction) && ready(world.mBeams.Groups());
}

bool SceneEffects::Apply(const SimFrame& frame) {
    if (!good) return false;
    ParticleServices scope(library,resources,counts,buffers);
    view.Apply(frame,world);
    if (auto& list=frame.mWorldParticles) {
        counts.particles+=list->particles.size();
        counts.trails+=list->trails.size();
        counts.beams+=list->beams.size();
    }
    return true;
}

bool SceneEffects::Draw(const Camera& camera,bool underwater,float fraction) {
    if (!good || !view.enabled) return good;
    ParticleServices scope(library,resources,counts,buffers);
    view.Draw(renderer,world,camera,underwater,fraction);
    return good=world.Pools().Initialized();
}

bool SceneEffects::Refract(const Camera& camera,float fraction,
                           const std::shared_ptr<gal::RenderTarget>& color,
                           const std::shared_ptr<gal::DepthStencilTarget>& depth) {
    if (!good || !view.enabled || !world.HasRefraction()) return good;
    if (CD3DDevice::graphicsFidelity<2) {                                       // 0xa03613
        world.ClearRefraction();
        return true;
    }
    if (!color) return good=false;
    ParticleServices scope(library,resources,counts,buffers);
    const auto& desc=color->GetContext();
    if (!copy || copy->GetContext().width!=desc.width || copy->GetContext().height!=desc.height ||
        copy->GetContext().format!=desc.format) {
        copy=renderer.CreateRenderTarget({desc.width,desc.height,desc.format});
        if (!copy) return good=false;
    }
    view.Capture(renderer,color,copy);
    struct Source final : ID3DRenderTarget {
        std::shared_ptr<gal::RenderTarget> texture;
        std::shared_ptr<gal::RenderTarget> GetTarget() const override { return texture; }
    } source;
    source.texture=copy;
    gal::OutputContext previous;
    gal::Viewport viewport{};
    renderer.GetOutput(previous);
    renderer.GetViewport(viewport);
    renderer.SetOutput({color,depth,~0u,~0u});
    renderer.BeginScene();
    view.Refract(renderer,world,camera,fraction,&source);
    renderer.EndScene();
    renderer.GetPipelineState()->ClearTextures();
    renderer.SetOutput(previous);
    renderer.SetViewport(viewport);
    ++counts.refractions;
    return true;
}

bool SceneEffects::RefractInScene(const Camera& camera,float fraction,ID3DRenderTarget* source) {
    if (!good || !view.enabled || !world.HasRefraction()) return good;
    if (!source) return false;
    ParticleServices scope(library,resources,counts,buffers);
    view.Refract(renderer,world,camera,fraction,source);
    ++counts.refractions;
    return true;
}
} // namespace Moho::draw
