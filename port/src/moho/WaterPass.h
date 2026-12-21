#pragma once
#include "Camera.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace Moho::draw::water {

struct Quality {
    int value=-1;
    template<class Shaders>
    void Configure(Shaders& shaders,int requested,int maximum=3) {               // 0xa01b80
        int q=std::clamp(requested,0,std::max(maximum,0));
        if (q==value) return;
        value=q;
        if (shaders.SetGlobalDefine("WATER_QUALITY",std::to_string(q),{"Water"}))
            shaders.Recompile();
    }
    bool Reflections() const { return value>1; }
};

using Kernel=std::array<gpg::Vector4,15>;
Kernel Gaussian(unsigned width,unsigned height,float sigma,float angle,
                float multiplier,float spacing);                                // 0x9fc810

// A single vertical filter on the reflected image. The output is a second
// texture, since the material will sample it while drawing the water surface.
template<class Host>
void Blur(Host& host,unsigned width,unsigned height) {                           // 0x9fc450
    unsigned w=width/2,h=height/2;
    host.ClearTextures();
    host.Viewport(w,h);
    host.ScreenOffset(.5f/w,.5f/h);
    auto kernel=Gaussian(w,h,2.f,1.57079637f,1.f,2.f);
    host.Samples(kernel.data(),unsigned(kernel.size()));
    host.Filter();
    host.ScreenOffset(.5f/width,.5f/height);
}

struct Reflection {
    float elevation=0;
    bool terrain=false,sky=false,models=false;
    Camera view;
    void Set(const Camera&,bool water,float waterElevation,float level);

    // The reflected camera uses the combined reflected projection. Keep
    // distance tests on the main camera's LOD plane while querying this hull.
    template<class Host>
    bool Draw(Host& host,unsigned width,unsigned height,const Camera& main,
              const std::array<gpg::Vector4,4>& shadowOffsets) const {         // 0xa01050
        if (width<2 || height<2) return false;
        host.Projection(view.matrices.projection);
        host.Target();
        host.Viewport(width/2,height/2);
        host.Clear();
        gpg::Vector3 point{0,elevation,0},normal{0,1,0};
        host.Clip(1,&point,&normal,&view.matrices.projection);
        host.Override("InverseCullState");
        if (terrain) {
            host.Cull(view);
            host.Z(view);
            host.Opaque(view);
        }
        if (sky) host.Sky(view);
        if (models) host.Models(view,main.scaled,elevation,2,3,2);
        if (terrain) host.Blended(view);
        host.Clip(1,nullptr,nullptr,nullptr);
        host.Override(nullptr);
        Blur(host,width,height);
        host.Samples(shadowOffsets.data(),4);
        host.Projection(main.matrices.viewProjection);
        return host.Good();
    }
};
} // namespace Moho::draw::water
