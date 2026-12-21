#include "gpg/RenderTargets.h"
#include "gpg/FrameCommands.h"
#include <windows.h>
#include <d3d10.h>

namespace gpg::gal {

// 0x133d060. Unmapped GAL formats return DXGI_FORMAT_UNKNOWN. That DXGI
// value occurs three times and the original forward search picks GAL 0.
static constexpr struct { uint32_t dxgi, gal; } color10[]{
    {0,0},{24,1},{28,2},{88,3},{86,4},{0,5},{85,6},{35,7},{41,9},{0,11}
};
static constexpr DXGI_FORMAT depth10[]{ // 0x133d0d8
    DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_D32_FLOAT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_D24_UNORM_S8_UINT,
    DXGI_FORMAT_R24_UNORM_X8_TYPELESS,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_D16_UNORM,DXGI_FORMAT_UNKNOWN
};

uint32_t TargetFormat10(uint32_t gal) { // 0xbb80c0
    for (auto p : color10) if (p.gal==gal) return p.dxgi;
    return DXGI_FORMAT_UNKNOWN;
}
uint32_t DepthFormat10(uint32_t gal) {
    return gal<8 ? depth10[gal] : DXGI_FORMAT_UNKNOWN;
}
uint32_t RenderFormat10(uint32_t dxgi) { // 0xbb80e0
    for (auto p : color10) if (p.dxgi==dxgi) return p.gal;
    return 11;
}

RenderTargetD3D10::RenderTargetD3D10(ID3D10Texture2D* t, ID3D10RenderTargetView* r,
                                     ID3D10ShaderResourceView* v)
    : texture_(t), target_(r), shader_(v) { // 0xbb7e00, 0xbb7f60
    D3D10_TEXTURE2D_DESC desc{};
    t->GetDesc(&desc);
    context_.format = RenderFormat10(desc.Format);
    context_.width = desc.Width;
    context_.height = desc.Height;
}
RenderTargetD3D10::RenderTargetD3D10(const RenderTargetContext& c, ID3D10Texture2D* t,
                                     ID3D10RenderTargetView* r, ID3D10ShaderResourceView* v)
    : RenderTarget(c), texture_(t), target_(r), shader_(v) {} // 0xbb7e80, 0xbb7fd0

RenderTargetD3D10::~RenderTargetD3D10() { Reset(); } // 0xbb7de0, 0xbb7f00
void RenderTargetD3D10::Reset() { // 0xbb8020
    if (texture_) texture_->Release();
    texture_ = nullptr;
    if (target_) target_->Release();
    target_ = nullptr;
    if (shader_) shader_->Release();
    shader_ = nullptr;
    context_ = {};
}

DepthStencilTargetD3D10::DepthStencilTargetD3D10(const DepthStencilTargetContext& c,
                                                 ID3D10Texture2D* t, ID3D10DepthStencilView* r,
                                                 ID3D10ShaderResourceView* v)
    : DepthStencilTarget(c), texture_(t), target_(r), shader_(v) {} // 0xbafa20, 0xbafb00
DepthStencilTargetD3D10::~DepthStencilTargetD3D10() { // 0xbafa00, 0xbafaa0
    Reset();
    // The original destructor leaks the extra reference from CreateShaderResourceView.
    if (shader_) shader_->Release();
}
void DepthStencilTargetD3D10::Reset() { // 0xbafb60
    if (texture_) texture_->Release();
    texture_ = nullptr;
    if (target_) target_->Release();
    target_ = nullptr;
    // SC2 leaves the depth shader view at +0x30 untouched, even on destruction.
    context_ = {};
}

std::shared_ptr<RenderTargetD3D10> CreateRenderTarget10(ID3D10Device* d, const RenderTargetContext& c) {
    D3D10_TEXTURE2D_DESC desc{}; // 0xbb0e40
    desc.Width = c.width;
    desc.Height = c.height;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = DXGI_FORMAT(TargetFormat10(c.format));
    desc.BindFlags = D3D10_BIND_RENDER_TARGET | D3D10_BIND_SHADER_RESOURCE;
    ID3D10Texture2D* t = nullptr;
    d->CreateTexture2D(&desc,nullptr,&t);
    ID3D10RenderTargetView* r = nullptr;
    d->CreateRenderTargetView(t,nullptr,&r);
    D3D10_SHADER_RESOURCE_VIEW_DESC view{};
    view.Format = desc.Format;
    view.ViewDimension = D3D10_SRV_DIMENSION_TEXTURE2D;
    view.Texture2D.MipLevels = desc.MipLevels;
    ID3D10ShaderResourceView* v = nullptr;
    d->CreateShaderResourceView(t,&view,&v);
    FrameCommands10(d).SetViewport({0,0,desc.Width,desc.Height,0.0f,1.0f});
    return std::make_shared<RenderTargetD3D10>(c,t,r,v);
}

std::shared_ptr<CubeRenderTargetD3D10> CreateCubeRenderTarget10(const CubeRenderTargetContext&) {
    return std::make_shared<CubeRenderTargetD3D10>(); // 0xbb1020
}

std::shared_ptr<DepthStencilTargetD3D10> CreateDepthStencilTarget10(ID3D10Device* d,
                                                                   const DepthStencilTargetContext& c) {
    D3D10_TEXTURE2D_DESC desc{}; // 0xbb1070
    desc.Width = c.width;
    desc.Height = c.height;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = DXGI_FORMAT(DepthFormat10(c.format));
    desc.BindFlags = D3D10_BIND_DEPTH_STENCIL;
    if (c.asTexture) desc.BindFlags |= D3D10_BIND_SHADER_RESOURCE;
    ID3D10Texture2D* t = nullptr;
    d->CreateTexture2D(&desc,nullptr,&t);
    D3D10_DEPTH_STENCIL_VIEW_DESC depth{};
    depth.Format = desc.Format;
    depth.ViewDimension = D3D10_DSV_DIMENSION_TEXTURE2D;
    ID3D10DepthStencilView* r = nullptr;
    d->CreateDepthStencilView(t,&depth,&r);
    ID3D10ShaderResourceView* v = nullptr;
    if (c.asTexture) {
        D3D10_SHADER_RESOURCE_VIEW_DESC view{};
        view.Format = desc.Format;
        view.ViewDimension = D3D10_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = 1;
        d->CreateShaderResourceView(t,&view,&v);
    }
    return std::make_shared<DepthStencilTargetD3D10>(c,t,r,v);
}

Views10 ResolveViews10(const OutputContext& c) { // 0xbb2010
    Views10 v{};
    if (c.colors[0]) v.first = static_cast<RenderTargetD3D10*>(c.colors[0].get())->Target();
    if (c.depth) v.depth = static_cast<DepthStencilTargetD3D10*>(c.depth.get())->Target();
    return v;
}

} // namespace gpg::gal
