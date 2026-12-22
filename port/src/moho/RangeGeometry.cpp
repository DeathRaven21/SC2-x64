#include "RangeRenderer.h"
#include "gpg/GraphicsBuffer.h"
#include <cstring>

namespace Moho {
void RangeRenderer::Prepare(ID3DDeviceResources& resources,ShaderBindings& shaders) {
    // Two 37-vertex loops share positions, with distinct shader attributes.
    // The disk uses the first loop and the annulus joins the two loops.
    if (!geometry || !indices) return;
    struct Vertex { float x,y,a,b,c; };
    Vertex vertices[75];
    uint16_t triangles[37][9];
    for (uint16_t i=0;i<37;++i) {
        long double angle=static_cast<long double>(i)*.1698158085346222f;
        float x=float(draw::Cosine(angle)),y=float(draw::Sine(angle));
        vertices[i]={x,y,1,1,0};
        vertices[37+i]={x,y,0,0,1};
        uint16_t j=(i+1)%37;
        uint16_t strip[]{74,i,j,j,i,uint16_t(j+37),uint16_t(j+37),i,uint16_t(i+37)};
        std::memcpy(triangles[i],strip,sizeof strip);
    }
    vertices[74]={0,0,1,0,0};
    void* dst=geometry->Lock(0,0,0);
    if (!dst) return;
    std::memcpy(dst,vertices,sizeof vertices);
    geometry->Unlock();
    dst=indices->Lock(0,0,0);
    if (!dst) return;
    std::memcpy(dst,triangles,sizeof triangles);
    indices->Unlock();

    featherOut=shaders.GetProgram("/effects/stencil.hlsl","Range",{{"FEATHER_OUT","1"}},
                                  "RangeState",16,true,true);
    featherIn=shaders.GetProgram("/effects/stencil.hlsl","Range",{{"FEATHER_IN","1"}},
                                 "RangeCutoutState",16,true,true);
    blend=shaders.GetProgram("/effects/frame.hlsl","RangeBlend",{},"RangeBlendState",3,true,true);
    sourceMap=shaders.GetBinding(blend,"SourceMap","ScreenSampler");
    quad.Initialize(resources,shaders);
}
} // namespace Moho