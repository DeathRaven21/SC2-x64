#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/RenderTargets.h"

using namespace gpg::gal;
using U = uint32_t;

static void Check(bool condition) { if (!condition) std::abort(); }
static inline void Context(const RenderTargetContext& c) {
    U words[]{c.width,c.height,c.format,U(c.asTexture),c.sampleType,c.sampleQuality,c.option1c};
    floats::Print(words);
}
static inline void Context(const DepthStencilTargetContext& c) {
    U words[]{c.width,c.height,c.format,U(c.asTexture),c.sampleType,c.sampleQuality,c.option1c,c.option20};
    floats::Print(words);
}
static inline void Context(const CubeRenderTargetContext& c) {
    U words[]{c.edge,c.format};
    floats::Print(words);
}

struct TargetCase {
    RenderTargetContext color;
    DepthStencilTargetContext depth;
    CubeRenderTargetContext cube;
    U stage, face;
    bool reset;
};
static U fail, width, height;
static HRESULT result;

template<class Apply>
static int Run(int n, Apply apply) {
    floats::Random r{0xb9c300};
    for (int i=0; i<n; ++i) {
        TargetCase c{};
        c.color = RenderTargetContext(r.Next(),r.Next(),(i/4)%12);
        c.depth = DepthStencilTargetContext(r.Next(),r.Next(),(i/48)%8);
        c.cube = CubeRenderTargetContext(r.Next(),(i/384)%8);
        c.color.asTexture = i&1;
        c.depth.asTexture = i&2;
        c.color.sampleType = r.Next()%17; c.color.sampleQuality = r.Next(); c.color.option1c = r.Next();
        c.depth.sampleType = r.Next()%17; c.depth.sampleQuality = r.Next(); c.depth.option1c = r.Next();
        c.depth.option20 = r.Next();
        c.stage = r.Next(); c.face = r.Next()%6; c.reset = (i%7==3);
        fail = (i%3==0) ? 0 : r.Next();
        result = i%5 ? S_OK : E_FAIL;
        width = r.Next(); height = r.Next();
        apply(c);
        std::putchar('\n');
    }
    return 0;
}
