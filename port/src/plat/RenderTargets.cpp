#include "gpg/RenderTargets.h"
#include <windows.h>
#include <d3d9.h>

namespace gpg::gal {

template<class T>
static void Release(T*& p) {
    if (p) p->Release();
    p = nullptr;
}

CubeRenderTargetD3D9::CubeRenderTargetD3D9(const CubeRenderTargetContext& c, IDirect3DCubeTexture9* t)
    : CubeRenderTarget(c), texture_(t) { // 0xb9ad70, 0xb9ae40
    for (unsigned i=0; i<6; ++i)
        t->GetCubeMapSurface(D3DCUBEMAP_FACES(i),0,&faces_[i]);
}
CubeRenderTargetD3D9::~CubeRenderTargetD3D9() { Reset(); } // 0xb9ad50, 0xb9ade0
void CubeRenderTargetD3D9::Reset() { // 0xb9ae90
    for (auto& face : faces_) Release(face);
    Release(texture_);
    context_ = {};
}

RenderTargetD3D9::RenderTargetD3D9(IDirect3DDevice9* d, IDirect3DSurface9* s)
    : device_(d), surface_(s) { ReadSize(); } // 0xbaada0

RenderTargetD3D9::RenderTargetD3D9(IDirect3DDevice9* d, const RenderTargetContext& c, IDirect3DSurface9* s)
    : RenderTargetD3D9(d,s) { // 0xbaae10 overwrites both reported dimensions with the request.
    context_ = c;
}

RenderTargetD3D9::RenderTargetD3D9(IDirect3DDevice9* d, const RenderTargetContext& c, IDirect3DTexture9* t)
    : RenderTarget(c), device_(d), texture_(t) { // 0xbaaee0, 0xbab000
    if (FAILED(t->GetSurfaceLevel(0,&surface_))) Reset();
    else ReadSize();
}

void RenderTargetD3D9::ReadSize() { // 0xbaafc0
    D3DSURFACE_DESC desc{};
    surface_->GetDesc(&desc);
    context_.width = desc.Width;
    context_.height = desc.Height;
}
RenderTargetD3D9::~RenderTargetD3D9() { Reset(); } // 0xbaad80, 0xbaaf60
void RenderTargetD3D9::Reset() { // 0xbab090
    Release(surface_);
    Release(texture_);
    context_ = {};
}
void RenderTargetD3D9::Bind(uint32_t stage) { device_->SetTexture(stage,texture_); } // 0xbab0e0
void* RenderTargetD3D9::GetDC() const { // 0xbab140
    HDC dc = nullptr;
    if (surface_) surface_->GetDC(&dc);
    return dc;
}

DepthStencilTargetD3D9::DepthStencilTargetD3D9(IDirect3DDevice9* d, const DepthStencilTargetContext& c,
                                               IDirect3DSurface9* s)
    : DepthStencilTarget(c), device_(d), surface_(s) {} // 0xb9aff0

DepthStencilTargetD3D9::DepthStencilTargetD3D9(IDirect3DDevice9* d, const DepthStencilTargetContext& c,
                                               IDirect3DTexture9* t)
    : DepthStencilTarget(c), device_(d), texture_(t) { // 0xb9b0a0, 0xb9b210
    if (FAILED(t->GetSurfaceLevel(0,&surface_))) Reset();
}
DepthStencilTargetD3D9::~DepthStencilTargetD3D9() { Reset(); } // 0xb9afd0, 0xb9b120
void DepthStencilTargetD3D9::Reset() { // 0xb9b270
    Release(surface_);
    Release(texture_);
    context_ = {};
}
void DepthStencilTargetD3D9::Bind(uint32_t stage) { device_->SetTexture(stage,texture_); } // 0xb9b2e0

// 0x133d690, 0x133c8f4 and 0x133c64c. The cube table stops at G16R16.
static constexpr D3DFORMAT color9[]{
    D3DFMT_UNKNOWN,D3DFMT_A2R10G10B10,D3DFMT_A8R8G8B8,D3DFMT_X8R8G8B8,
    D3DFMT_A1R5G5B5,D3DFMT_X1R5G5B5,D3DFMT_R5G6B5,D3DFMT_G16R16,
    D3DFMT_A8R8G8B8,D3DFMT_R32F,D3DFORMAT(MAKEFOURCC('N','U','L','L')),D3DFMT_UNKNOWN
};
static constexpr D3DFORMAT depth9[]{
    D3DFMT_UNKNOWN,D3DFMT_D32,D3DFMT_D15S1,D3DFMT_D24S8,D3DFMT_D24X8,
    D3DFMT_D24X4S4,D3DFMT_D16,D3DFMT_D24FS8
};

uint32_t TargetFormat9(uint32_t gal) { return gal<12 ? color9[gal] : D3DFMT_UNKNOWN; } // 0xbab130
uint32_t DepthFormat9(uint32_t gal) { return gal<8 ? depth9[gal] : D3DFMT_UNKNOWN; }   // 0xb9b310

std::shared_ptr<RenderTargetD3D9> CreateRenderTarget9(IDirect3DDevice9* d, const RenderTargetContext& c) {
    d->EvictManagedResources(); // 0xb9c300
    const D3DFORMAT f = D3DFORMAT(TargetFormat9(c.format));
    if (c.asTexture) {
        IDirect3DTexture9* t = nullptr;
        d->CreateTexture(c.width,c.height,1,D3DUSAGE_RENDERTARGET,f,D3DPOOL_DEFAULT,&t,nullptr);
        if (!t) return {};
        return std::make_shared<RenderTargetD3D9>(d,c,t);
    }
    IDirect3DSurface9* s = nullptr;
    d->CreateRenderTarget(c.width,c.height,f,D3DMULTISAMPLE_TYPE(c.sampleType),c.sampleQuality,
                          FALSE,&s,nullptr);
    if (!s) return {};
    return std::make_shared<RenderTargetD3D9>(d,c,s);
}

std::shared_ptr<CubeRenderTargetD3D9> CreateCubeRenderTarget9(IDirect3DDevice9* d,
                                                            const CubeRenderTargetContext& c) {
    const D3DFORMAT f = c.format<8 ? color9[c.format] : D3DFMT_UNKNOWN; // 0xb9c510
    IDirect3DCubeTexture9* t = nullptr;
    d->CreateCubeTexture(c.edge,1,D3DUSAGE_RENDERTARGET,f,D3DPOOL_DEFAULT,&t,nullptr);
    if (!t) return {};
    return std::make_shared<CubeRenderTargetD3D9>(c,t);
}

std::shared_ptr<DepthStencilTargetD3D9> CreateDepthStencilTarget9(IDirect3DDevice9* d,
                                                                const DepthStencilTargetContext& c) {
    const D3DFORMAT f = D3DFORMAT(DepthFormat9(c.format)); // 0xb9c5e0
    if (c.asTexture) {
        IDirect3DTexture9* t = nullptr;
        d->CreateTexture(c.width,c.height,1,D3DUSAGE_DEPTHSTENCIL,f,D3DPOOL_DEFAULT,&t,nullptr);
        if (!t) return {};
        return std::make_shared<DepthStencilTargetD3D9>(d,c,t);
    }
    IDirect3DSurface9* s = nullptr;
    d->CreateDepthStencilSurface(c.width,c.height,f,D3DMULTISAMPLE_NONE,0,FALSE,&s,nullptr);
    return std::make_shared<DepthStencilTargetD3D9>(d,c,s);
}

// 0xb9d3f0. Preserve present targets carrying null driver handles.
Surfaces9 ResolveSurfaces9(const OutputContext& c) {
    Surfaces9 s;
    if (c.colors[0]) {
        s.first = static_cast<RenderTargetD3D9*>(c.colors[0].get())->Surface();
        if (c.colors[1]) s.second = static_cast<RenderTargetD3D9*>(c.colors[1].get())->Surface();
    } else if (c.cube) {
        s.cubeFace = static_cast<CubeRenderTargetD3D9*>(c.cube.get())->Face(c.face);
    }
    if (c.depth) s.depth = static_cast<DepthStencilTargetD3D9*>(c.depth.get())->Surface();
    return s;
}

} // namespace gpg::gal
