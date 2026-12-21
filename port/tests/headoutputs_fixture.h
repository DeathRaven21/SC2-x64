#pragma once
#include "targets_fixture.h"
#include "../include/gpg/DisplayOutputs.h"

static constexpr unsigned limit=4;
static IDirect3DDevice9Vtbl v9{};
static IDirect3DDevice9 d9{&v9};
static IDirect3DSurface9Vtbl surfaceV{};
static IDirect3DSurface9 surfaces[2*limit];
static ID3D10DeviceVtbl v10{};
static ID3D10Device d10{&v10};
static IDXGISwapChainVtbl chainV{};
static IDXGISwapChain chains[limit];
static ID3D10Texture2DVtbl textureV{};
static ID3D10Texture2D textures[2*limit];
static ID3D10RenderTargetViewVtbl colorV{};
static ID3D10RenderTargetView colors[limit];
static ID3D10DepthStencilViewVtbl depthV{};
static ID3D10DepthStencilView depths[limit];
static ID3D10ShaderResourceViewVtbl shaderV{};
static ID3D10ShaderResourceView shaders[limit];
static U indexNow, reads, samples, quality;

static HRESULT STDMETHODCALLTYPE GetBack(IDirect3DDevice9* d,UINT i,UINT n,D3DBACKBUFFER_TYPE type,IDirect3DSurface9** out) {
    Check(d==&d9 && i<limit && !n && type==D3DBACKBUFFER_TYPE_MONO && !*out);
    std::printf("B%u",i);
    *out=surfaces+i; indexNow=i; reads=0;
    return result;
}
static HRESULT STDMETHODCALLTYPE Clear9(IDirect3DDevice9* d,DWORD n,const D3DRECT* rects,DWORD flags,D3DCOLOR color,
                                        float z,DWORD stencil) {
    Check(d==&d9 && !n && !rects);
    std::printf("C%lx,%lx,%x,%lx ",flags,color,floats::Bits(z),stencil);
    return result;
}
static HRESULT STDMETHODCALLTYPE Present9(IDirect3DDevice9* d,const RECT* from,const RECT* to,HWND w,const RGNDATA* region) {
    Check(d==&d9 && !from && !to && !w && !region);
    std::putchar('P'); return result;
}
static HRESULT STDMETHODCALLTYPE GetSize9(IDirect3DSurface9* p,D3DSURFACE_DESC* desc) {
    Check(p==surfaces+indexNow);
    std::putchar('G');
    *desc={};
    desc->Width=width+indexNow+reads;
    desc->Height=height-indexNow-reads;
    desc->MultiSampleType=D3DMULTISAMPLE_TYPE(samples); desc->MultiSampleQuality=quality;
    ++reads;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateDepth9(IDirect3DDevice9* d,UINT w,UINT h,D3DFORMAT f,D3DMULTISAMPLE_TYPE m,
                                              DWORD q,BOOL discard,IDirect3DSurface9** out,HANDLE* shared) {
    Check(d==&d9 && !shared && !*out);
    std::printf("D%x,%x,%x,%u,%lx,%d ",w,h,U(f),U(m),q,discard);
    if (fail&(1u<<indexNow)) return E_FAIL;
    *out=surfaces+limit+indexNow;
    return result;
}
static ULONG STDMETHODCALLTYPE Drop9(IDirect3DSurface9* s) {
    std::printf("s%u",unsigned(s-surfaces)); return 0;
}
static HRESULT STDMETHODCALLTYPE Set9(IDirect3DDevice9* d,DWORD slot,IDirect3DSurface9* s) {
    Check(d==&d9);
    std::printf("T%lu,%d ",slot,s ? int(s-surfaces) : -1);
    return result;
}
static HRESULT STDMETHODCALLTYPE SetDepth9(IDirect3DDevice9* d,IDirect3DSurface9* s) {
    Check(d==&d9); std::printf("Z%d",s ? int(s-surfaces) : -1);
    return result;
}

static HRESULT STDMETHODCALLTYPE GetBuffer10(IDXGISwapChain* p,UINT i,REFIID id,void** out) {
    const GUID expected{0x9b7e4c04,0x342c,0x4106,{0xa1,0x9f,0x4f,0x27,0x04,0xf6,0x89,0xf0}};
    Check(!i && std::memcmp(&id,&expected,sizeof id)==0);
    indexNow=U(p-chains); reads=0;
    std::printf("Q%u",indexNow);
    *out=textures+indexNow;
    return result;
}
static void STDMETHODCALLTYPE GetSize10(ID3D10Texture2D* p,D3D10_TEXTURE2D_DESC* desc) {
    Check(p==textures+indexNow);
    std::putchar('g');
    *desc={};
    desc->Width=width+indexNow+reads; desc->Height=height-indexNow-reads;
    desc->Format=DXGI_FORMAT(reads ? 24 : 28);
    desc->MipLevels=1+indexNow;
    desc->SampleDesc={samples,quality};
    ++reads;
}
static HRESULT STDMETHODCALLTYPE CreateView(ID3D10Device* d,ID3D10Resource* t,const D3D10_RENDER_TARGET_VIEW_DESC* desc,
                                           ID3D10RenderTargetView** out) {
    Check(d==&d10 && (void*)t==textures+indexNow && !desc && !*out);
    std::putchar('V');
    if (fail&(16u<<indexNow)) return E_FAIL;
    *out=colors+indexNow;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateShader(ID3D10Device* d,ID3D10Resource* t,const D3D10_SHADER_RESOURCE_VIEW_DESC* desc,
                                             ID3D10ShaderResourceView** out) {
    Check(d==&d10 && (void*)t==textures+indexNow && !*out);
    floats::Print(*desc);
    if (fail&(256u<<indexNow)) return E_FAIL;
    *out=shaders+indexNow;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateDepth10(ID3D10Device* d,const D3D10_TEXTURE2D_DESC* desc,
                                              const D3D10_SUBRESOURCE_DATA* data,ID3D10Texture2D** out) {
    Check(d==&d10 && !data && !*out);
    floats::Print(*desc);
    *out=textures+limit+indexNow;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateDepthView(ID3D10Device* d,ID3D10Resource* t,const D3D10_DEPTH_STENCIL_VIEW_DESC* desc,
                                                ID3D10DepthStencilView** out) {
    Check(d==&d10 && (void*)t==textures+limit+indexNow && !*out);
    std::printf("d%u,%u,%u ",U(desc->Format),U(desc->ViewDimension),desc->Texture2D.MipSlice);
    if (fail&(4096u<<indexNow)) return E_FAIL;
    *out=depths+indexNow;
    return result;
}
static void STDMETHODCALLTYPE Set10(ID3D10Device* d,UINT count,ID3D10RenderTargetView*const* r,ID3D10DepthStencilView* z) {
    Check(d==&d10 && count==1);
    std::printf("O%d,%d ",*r ? int(*r-colors) : -1,z ? int(z-depths) : -1);
}
static ULONG STDMETHODCALLTYPE DropTexture(ID3D10Texture2D* t) { std::printf("t%u",unsigned(t-textures)); return 0; }
static ULONG STDMETHODCALLTYPE DropColor(ID3D10RenderTargetView* r) { std::printf("r%u",unsigned(r-colors)); return 0; }
static ULONG STDMETHODCALLTYPE DropDepth(ID3D10DepthStencilView* z) { std::printf("z%u",unsigned(z-depths)); return 0; }
static ULONG STDMETHODCALLTYPE DropShader(ID3D10ShaderResourceView* v) { std::printf("v%u",unsigned(v-shaders)); return 0; }

template<class Apply>
static int RunOutputs(int n,Apply apply) {
    v9.GetBackBuffer=GetBack; v9.Clear=Clear9; v9.Present=Present9; v9.CreateDepthStencilSurface=CreateDepth9;
    v9.SetRenderTarget=Set9; v9.SetDepthStencilSurface=SetDepth9;
    surfaceV.GetDesc=GetSize9; surfaceV.Release=Drop9;
    chainV.GetBuffer=GetBuffer10;
    v10.CreateRenderTargetView=CreateView; v10.CreateShaderResourceView=CreateShader;
    v10.CreateTexture2D=CreateDepth10; v10.CreateDepthStencilView=CreateDepthView;
    v10.OMSetRenderTargets=Set10;
    textureV.GetDesc=GetSize10; textureV.Release=DropTexture;
    colorV.Release=DropColor; depthV.Release=DropDepth; shaderV.Release=DropShader;
    for (auto& s : surfaces) s.lpVtbl=&surfaceV;
    for (auto& t : textures) t.lpVtbl=&textureV;
    for (auto& p : chains) p.lpVtbl=&chainV;
    for (auto& r : colors) r.lpVtbl=&colorV;
    for (auto& z : depths) z.lpVtbl=&depthV;
    for (auto& v : shaders) v.lpVtbl=&shaderV;
    floats::Random rng{0xb9ee00};
    for (int i=0;i<n;++i) {
        width=rng.Next(); height=rng.Next(); samples=(i/4)%17; quality=rng.Next();
        result=(i%3==0) ? E_FAIL : S_OK;
        fail=(i%5==0) ? 0 : rng.Next();
        apply(1+i%limit);
        std::putchar('\n');
    }
    return 0;
}
