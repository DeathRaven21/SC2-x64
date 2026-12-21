#pragma once
#include "Camera.h"
#include "TerrainDraw.h"

namespace Moho::draw {

// Screen depths in the water and terrain programs are linear eye distances.
// Derive the near and far planes from the actual projection, even when zoomed.
gpg::Vector4 OrthoDepth(const Camera&);

struct SceneDepth {
    unsigned head=0,width=0,height=0;
    bool terrain=true,objects=true,water=false,visibility=false,postprocess=false;
    gpg::gal::RenderTarget* fogIntel=nullptr;

    // 0xa008b0. The return value indicates live projected decals. If their
    // pass changed the outputs, restore the depth target before drawing units.
    template<class Host>
    bool Draw(const Camera& camera,Host& host) const {
        host.BindDepth(head);
        host.Viewport(0,0,width,height,0.f,1.f);
        host.Clear(true,true,true,0,1.f,0);
        host.SetOrthoDepth(OrthoDepth(camera));
        const bool linear=water || visibility || postprocess;
        if (terrain) {
            host.Terrain(camera,TerrainLayer::Depth(0,false,linear,visibility,fogIntel));
            if (water && visibility)
                host.Terrain(camera,TerrainLayer::Depth(0,true,linear,visibility,fogIntel));
        }
        bool decals=false;
        if (!host.IsHeadDepth(head)) decals=host.Decals(camera,head);
        if (objects && linear) {
            if (decals) host.BindDepth(head);
            host.Override(visibility?"DepthFogOfWarOutState":"DepthOutState");
            host.Objects(camera,fogIntel,water,(visibility || postprocess)?3u:1u);
            host.Override(nullptr);
        }
        return decals;
    }
};
} // namespace Moho::draw