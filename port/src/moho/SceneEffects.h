#pragma once
#include "Camera.h"
#include "ParticleServices.h"
#include "WorldParticles.h"

namespace Moho {
struct SimFrame;
namespace draw {

// The world clock is measured in simulation ticks. Beam endpoints instead
// interpolate over just the fractional part of the current tick.
struct EffectView {
    int tick=0;
    bool enabled=true;                                                          // 0x1526873
    void Apply(const SimFrame&,IWorldParticles&);                               // 0xa8a1df
    static gpg::gal::Viewport Viewport(const Camera*,unsigned w,unsigned h);      // 0xa018e0
    template<class Render,class Target>
    static void Capture(Render& renderer,const Target& color,const Target& copy) {
        renderer.Stretch(color,copy,nullptr,nullptr,false);                     // 0xa00f00
    }
    template<class Render>
    void Draw(Render& renderer,IWorldParticles& world,const Camera& camera,
              bool underwater,float fraction) const {                          // 0xa01800
        if (!enabled) return;
        renderer.SetViewport(Viewport(&camera,0,0));
        world.Draw(camera,underwater,tick,fraction);
    }
    template<class Render>
    void Refract(Render& renderer,IWorldParticles& world,const Camera& camera,
                 float fraction,ID3DRenderTarget* source) const {               // 0xa01870
        renderer.SetViewport(Viewport(&camera,0,0));
        world.DrawRefraction(camera,tick,fraction,source);
    }
};

// Apply every received player update, including skipped display frames.
// Draw under water after opaque units and above water after blended units.
// Refract copies the finished world color outside the scene, before the HUD.
class SceneEffects {
    gpg::gal::Renderer& renderer;
    D3DShaderLibrary& library;
    D3DDeviceServices& resources;
    SceneEffectCounts counts;
    ParticleDeviceBuffers buffers;
    CWorldParticles world;
    std::shared_ptr<gpg::gal::RenderTarget> copy;
    EffectView view;
    bool good=true;
public:
    SceneEffects(gpg::gal::Renderer&,D3DShaderLibrary&,D3DDeviceServices&);
    ~SceneEffects()=default;
    SceneEffects(const SceneEffects&)=delete;
    SceneEffects& operator=(const SceneEffects&)=delete;
    bool Apply(const SimFrame&);
    bool Draw(const Camera&,bool underwater,float fraction);
    bool Refract(const Camera&,float fraction,const std::shared_ptr<gpg::gal::RenderTarget>& color,
                 const std::shared_ptr<gpg::gal::DepthStencilTarget>& depth);
    bool RefractInScene(const Camera&,float fraction,ID3DRenderTarget*);
    void ReleaseTargets() {
        copy.reset();
        world.ResetCache();
    }
    bool RestoreStreams() const;
    void DiscardRefraction() { world.ClearRefraction(); }
    bool HasRefraction() const { return world.HasRefraction(); }
    void SetEnabled(bool enabled) { view.enabled=enabled; }
    const SceneEffectCounts& Counts() const { return counts; }
    bool Good() const { return good; }
    bool Ready() const;
};
} // namespace draw
} // namespace Moho
