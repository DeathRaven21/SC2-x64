#pragma once
#include "targets_fixture.h"

static ID3D10DeviceVtbl dv{};
static ID3D10Device device{&dv};
static ID3D10Texture2DVtbl tv{};
static ID3D10Texture2D textures[3];
static ID3D10RenderTargetViewVtbl rv{};
static ID3D10RenderTargetView colors[2];
static ID3D10DepthStencilViewVtbl zv{};
static ID3D10DepthStencilView depthView{&zv};
static ID3D10ShaderResourceViewVtbl sv{};
static ID3D10ShaderResourceView shaders[3];
static U next, depthDrops, backFormat;

static int TextureId(ID3D10Texture2D* t) { return t ? int(t-textures) : -1; }
static int ColorId(ID3D10RenderTargetView* r) { return r ? int(r-colors) : -1; }
static int ShaderId(ID3D10ShaderResourceView* v) { return v ? int(v-shaders) : -1; }

static HRESULT STDMETHODCALLTYPE Texture2D(ID3D10Device* d,const D3D10_TEXTURE2D_DESC* desc,
                                          const D3D10_SUBRESOURCE_DATA* data,ID3D10Texture2D** out) {
    Check(d==&device && !data && !*out && next<2);
    std::putchar('T');
    floats::Print(*desc);
    U i=next++;
    if (fail&(1u<<i)) return E_FAIL;
    *out=textures+i;
    return result;
}
static HRESULT STDMETHODCALLTYPE ColorView(ID3D10Device* d,ID3D10Resource* t,
                                          const D3D10_RENDER_TARGET_VIEW_DESC* desc,ID3D10RenderTargetView** out) {
    Check(d==&device && !desc && !*out);
    std::printf("R%d",TextureId(reinterpret_cast<ID3D10Texture2D*>(t)));
    if (fail&4) return E_FAIL;
    *out=colors;
    return result;
}
static HRESULT STDMETHODCALLTYPE DepthView(ID3D10Device* d,ID3D10Resource* t,
                                          const D3D10_DEPTH_STENCIL_VIEW_DESC* desc,ID3D10DepthStencilView** out) {
    Check(d==&device && !*out);
    std::printf("Z%d,%u,%u,%u ",TextureId(reinterpret_cast<ID3D10Texture2D*>(t)),
                U(desc->Format),U(desc->ViewDimension),desc->Texture2D.MipSlice);
    if (fail&8) return E_FAIL;
    *out=&depthView;
    return result;
}
static HRESULT STDMETHODCALLTYPE ShaderView(ID3D10Device* d,ID3D10Resource* t,
                                           const D3D10_SHADER_RESOURCE_VIEW_DESC* desc,ID3D10ShaderResourceView** out) {
    Check(d==&device && !*out && next);
    std::printf("S%d,%u,%u,%u,%u ",TextureId(reinterpret_cast<ID3D10Texture2D*>(t)),
                U(desc->Format),U(desc->ViewDimension),desc->Texture2D.MostDetailedMip,desc->Texture2D.MipLevels);
    if (fail&(16u<<(next-1))) return E_FAIL;
    *out=shaders+next-1;
    return result;
}
static void STDMETHODCALLTYPE Viewport10(ID3D10Device* d,UINT count,const D3D10_VIEWPORT* vp) {
    Check(d==&device && count==1);
    std::putchar('V');
    floats::Print(*vp);
}
static void STDMETHODCALLTYPE SetOutput10(ID3D10Device* d,UINT count,ID3D10RenderTargetView*const* r,
                                         ID3D10DepthStencilView* z) {
    Check(d==&device && count==1 && (!z || z==&depthView));
    std::printf("A%d,%d ",ColorId(*r),z!=nullptr);
}
static void STDMETHODCALLTYPE GetDesc10(ID3D10Texture2D* t,D3D10_TEXTURE2D_DESC* desc) {
    Check(t==textures+2);
    std::putchar('B');
    *desc={};
    desc->Format=DXGI_FORMAT(backFormat);
    desc->Width=width; desc->Height=height;
}
static ULONG STDMETHODCALLTYPE DropColor(ID3D10RenderTargetView* r) {
    std::printf("r%d",ColorId(r)); return 0;
}
static ULONG STDMETHODCALLTYPE DropDepth(ID3D10DepthStencilView* z) {
    Check(z==&depthView); std::putchar('z'); return 0;
}
static ULONG STDMETHODCALLTYPE DropShader(ID3D10ShaderResourceView* v) {
    // Count the port's extra cleanup separately from the common transcript.
    if (v==shaders+1) ++depthDrops;
    else std::printf("s%d",ShaderId(v));
    return 0;
}
static ULONG STDMETHODCALLTYPE DropTexture(ID3D10Texture2D* t) {
    std::printf("t%d",TextureId(t)); return 0;
}
static void Setup() {
    dv.CreateTexture2D=Texture2D; dv.CreateRenderTargetView=ColorView;
    dv.CreateDepthStencilView=DepthView; dv.CreateShaderResourceView=ShaderView;
    dv.RSSetViewports=Viewport10; dv.OMSetRenderTargets=SetOutput10;
    tv.GetDesc=GetDesc10; tv.Release=DropTexture;
    sv.Release=DropShader; rv.Release=DropColor; zv.Release=DropDepth;
    for (auto& t : textures) t.lpVtbl=&tv;
    for (auto& r : colors) r.lpVtbl=&rv;
    for (auto& s : shaders) s.lpVtbl=&sv;
}
static void Start(const TargetCase& c) {
    next=depthDrops=0;
    U formats[]{0,2,24,28,35,41,85,86,88,90,96,110};
    backFormat=formats[c.color.format];
}
static void Handles(ID3D10Texture2D* a,ID3D10RenderTargetView* r,ID3D10ShaderResourceView* v,
                    ID3D10Texture2D* b,ID3D10DepthStencilView* z,ID3D10ShaderResourceView* s) {
    Check(!z || z==&depthView);
    std::printf("H%d,%d,%d,%d,%d,%d ",TextureId(a),ColorId(r),ShaderId(v),TextureId(b),z!=nullptr,ShaderId(s));
}
