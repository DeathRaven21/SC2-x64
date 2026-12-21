#pragma once
#include "ShadowCamera.h"
#include "gpg/Display.h"
#include "gpg/GraphicsContext.h"
#include <array>
#include <string>

namespace Moho::draw::shadow {

struct MapLayout {
    Quality quality{};
    gpg::gal::RenderTargetContext color;
    gpg::gal::DepthStencilTargetContext depth;
    std::array<gpg::Vector4,4> offsets{};
    bool stencil=false;

    void Select(const gpg::gal::Head&,int fidelity);                         // 0xa0c640
    bool Enabled() const { return quality.size>4; }

    template<class Library> void Configure(Library& shaders) const {         // 0xa0cb80
        if (!depth.asTexture) shaders.ForcePointFilter("ShadowSampler");
        const std::vector<std::string> techniques{"Terrain","Unit","Water"};
        bool changed=shaders.SetGlobalDefine("SHADOW_QUALITY",Enabled()?"1":"0",techniques);
        if (Enabled())
            changed|=shaders.SetGlobalDefine("SHADOW_COLOR_OUTPUT",depth.asTexture?"0":"1",techniques);
        else shaders.RemoveGlobalDefine("SHADOW_COLOR_OUTPUT");
        if (changed) shaders.Recompile();
    }

    static gpg::Vector4 DepthColumn(const gpg::Matrix4& m) {
        return {m.row[0][2],m.row[1][2],m.row[2][2],m.row[3][2]};
    }
    // 0xa0cf70, 0xa0cff0, 0xa0f040. Before drawing the depth pass, bind
    // the receiver transform and its biased depth separately. The caster
    // vertices use the unbiased orthographic depth even when warped.
    template<class Host> bool Draw(Host& host,const Projection& p,bool empty) const {
        constexpr gpg::Matrix4 identity{{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
        host.Sampling(empty?identity:p.sample,DepthColumn(empty?identity:p.compare),offsets);
        host.Clear(color.asTexture,true,stencil,0xffffffff,1.f,0);
        if (empty) return true;
        unsigned size=unsigned(quality.size);
        host.Viewport(0,0,size,size,0,1);
        if (color.asTexture) host.Override("DepthOutState");
        host.OrthoDepth(DepthColumn(p.ortho));
        bool ok=host.Casters(p.render,3);
        if (color.asTexture) host.Override(nullptr);
        return ok;
    }
};
} // namespace Moho::draw::shadow
