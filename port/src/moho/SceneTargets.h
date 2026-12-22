#pragma once
#include "STIMap.h"
#include "gpg/RenderTargets.h"
#include <array>

namespace Moho {
struct ID3DRenderTarget;
namespace draw {

// One pair of visibility buffers per display head. The first projection
// goes into visibility, then each blur pass alternates between the two.
struct SceneTargets {
    using Target=std::shared_ptr<gpg::gal::RenderTarget>;
    using Depth=std::shared_ptr<gpg::gal::DepthStencilTarget>;
    explicit SceneTargets(bool dual=false) : heads(dual ? 2u:1u) {}
    const unsigned heads;                                                     // +0x198
    std::array<std::shared_ptr<ID3DRenderTarget>,2> refraction;                // +0xc90
    std::array<Depth,2> depth;                                                 // +0xca0
    std::array<Target,2> linearDepth,temporary,visibility;                      // +0xcb0,+0xcc0,+0xcd0

    template<class Render>
    void AllocateVisibility(Render& renderer,int width,int height) {            // 0xa002b0
        gpg::gal::RenderTargetContext spec(unsigned(width/2),unsigned(height/2),2);
        for (unsigned i=0;i<heads;++i) {
            if (!visibility[i]) visibility[i]=renderer.CreateRenderTarget(spec);
            if (!temporary[i]) temporary[i]=renderer.CreateRenderTarget(spec);
        }
    }
    void ReleaseVisibility() {                                                 // 0xa004d0
        for (unsigned i=0;i<2;++i) {
            temporary[i].reset();
            visibility[i].reset();
        }
    }
};

// The player can attach a world before the viewport exists. Device creation
// uses the same map even when that happens. Its owner retains the STIMap.
struct SceneMapBinding {
    const STIMap* map=nullptr;
    template<class Render>
    void SetMap(Render& renderer,SceneTargets* targets,const STIMap* value) {   // 0xa04d80
        map=value;
        if (!targets) return;
        if (map) targets->AllocateVisibility(renderer,map->Width(),map->Height());
        else targets->ReleaseVisibility();
    }
};

} // namespace draw
} // namespace Moho
