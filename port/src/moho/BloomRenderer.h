#pragma once
#include "BloomPass.h"
#include "FrameQuad.h"
#include "ResourceManager.h"

namespace Moho::draw {
struct BloomRenderer : ResourceWatcher {
    BloomRenderer()=default;                                                   // 0x9fdf10
    ~BloomRenderer() override { Reset(); }                                     // 0x9fe000
    void Reset() {                                                             // 0x9f9910
        quad.Reset();
        for (auto& target:targets) target.reset();
    }
    void OnChanged(const char*) override {                                     // 0x9fc720
        ResourceWatcher::Reset();
        for (auto& sheet:textures) sheet.reset();
        for (auto& name:programs.names) name.clear();
    }
    std::shared_ptr<gpg::gal::RenderTarget> Target(unsigned i) const {
        return targets[i];                                                     // 0x9fe1d0
    }
    template<class Render>
    bool Initialize(Render& device,ID3DDeviceResources& resources,ShaderBindings& shaders,
                    unsigned width,unsigned height,unsigned monitor=0) {       // 0x9f7b70
        head=monitor;
        halfWidth=width/2;
        halfHeight=height/2;
        quarterWidth=halfWidth/2;
        quarterHeight=halfHeight/2;
        struct Allocator {
            Render& device;
            BloomRenderer& owner;
            bool Create(post::Surface surface,unsigned w,unsigned h,unsigned format) {
                auto& target=owner.targets[unsigned(surface)-unsigned(post::Surface::Half)];
                target=device.CreateRenderTarget(gpg::gal::RenderTargetContext(w,h,format));
                return bool(target);
            }
        } allocator{device,*this};
        if (!post::Allocate(allocator,width,height)) return false;
        quad.Initialize(resources,shaders);
        if (!programs.Initialize(shaders)) return false;
        palette=post::StarPalette();
        return true;
    }

    unsigned halfWidth=0,halfHeight=0,quarterWidth=0,quarterHeight=0,head=0;
    std::array<std::shared_ptr<gpg::gal::RenderTarget>,6> targets;
    FrameQuad quad;
    post::Programs programs;
    std::array<std::shared_ptr<ID3DTextureSheet>,3> textures;
    post::Palette palette{};
};
} // namespace Moho::draw