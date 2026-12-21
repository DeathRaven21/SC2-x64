#pragma once
#define CINTERFACE
#include "../include/gpg/PipelineState.h"
#include <d3d10.h>
#include <cstddef>
#include "float_fixture.h"
using namespace gpg::gal;
using U=uint32_t;
using Dev=ID3D10Device;
static ID3D10DeviceVtbl table{};
static Dev driver{&table};
static Dev* active=&driver;
static ID3D10RasterizerStateVtbl rv{};
static ID3D10DepthStencilStateVtbl dv{};
static ID3D10BlendStateVtbl bv{};
static ID3D10SamplerStateVtbl sv{};
static ID3D10RasterizerState raster[]{{&rv},{&rv}};
static ID3D10DepthStencilState depth[]{{&dv},{&dv}};
static ID3D10BlendState blend[]{{&bv},{&bv}};
static ID3D10SamplerState sampler{&sv};
static U missing,calls,refs;
static void Check(bool b) { if (!b) std::abort(); }
static ULONG STDMETHODCALLTYPE AddRef(Dev* d) {
    Check(d==active && !refs); std::putchar('+');
    return ++refs;
}
static ULONG STDMETHODCALLTYPE Release(Dev* d) {
    Check(d==active && refs==1); std::putchar('-');
    return --refs;
}
template<class T> static ULONG STDMETHODCALLTYPE Free(T* p) {
    Check(!refs);
    if (auto x=static_cast<void*>(p); x==&sampler) std::putchar('s');
    else for (int i=0;i<2;++i) {
        if (x==&raster[i]) std::putchar('r'+i);
        if (x==&depth[i]) std::putchar('d'+i);
        if (x==&blend[i]) std::putchar('b'+i);
    }
    return 0;
}
template<class T> static HRESULT Create(Dev* d,T** out,T* p) {
    Check(d==active && refs==1 && !*out);
    if (missing&(1u<<calls++)) return E_FAIL;
    *out=p;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Raster(Dev* d,const D3D10_RASTERIZER_DESC* desc,ID3D10RasterizerState** out) {
    floats::Print(*desc); return Create(d,out,raster+(calls>3));
}
static HRESULT STDMETHODCALLTYPE Depth(Dev* d,const D3D10_DEPTH_STENCIL_DESC* desc,ID3D10DepthStencilState** out) {
    // Two bytes of x86 stack padding separate the stencil masks and face descriptors.
    D3D10_DEPTH_STENCIL_DESC c=*desc;
    static_assert(offsetof(D3D10_DEPTH_STENCIL_DESC,FrontFace)==20);
    std::memset(reinterpret_cast<unsigned char*>(&c)+18,0,2);
    floats::Print(c); return Create(d,out,depth+(calls>3));
}
static HRESULT STDMETHODCALLTYPE Blend(Dev* d,const D3D10_BLEND_DESC* desc,ID3D10BlendState** out) {
    floats::Print(*desc); return Create(d,out,blend+(calls>3));
}
static HRESULT STDMETHODCALLTYPE Sampler(Dev* d,const D3D10_SAMPLER_DESC* desc,ID3D10SamplerState** out) {
    floats::Print(*desc); return Create(d,out,&sampler);
}
static void STDMETHODCALLTYPE RasterSet(Dev* d,ID3D10RasterizerState* p) {
    Check(d==active); std::printf("r%d",p ? int(p-raster) : -1);
}
static void STDMETHODCALLTYPE DepthSet(Dev* d,ID3D10DepthStencilState* p,UINT stencil) {
    Check(d==active && !stencil); std::printf("d%d",p ? int(p-depth) : -1);
}
static void STDMETHODCALLTYPE BlendSet(Dev* d,ID3D10BlendState* p,const FLOAT* f,UINT mask) {
    Check(d==active && !f && mask==~0u); std::printf("b%d",p ? int(p-blend) : -1);
}
static void STDMETHODCALLTYPE Samplers(Dev* d,UINT i,UINT n,ID3D10SamplerState*const* p) {
    Check(d==active && n==1 && (!*p||*p==&sampler));
    std::printf("%c%x",*p?'S':'s',i);
}
static void STDMETHODCALLTYPE Clear(Dev* d,UINT i,UINT n,ID3D10ShaderResourceView*const* p) {
    Check(d==active && n==1 && !*p);
    std::printf("t%x",i);
}
static void Setup() {
    table.AddRef=AddRef; table.Release=Release;
    table.CreateRasterizerState=Raster; table.CreateDepthStencilState=Depth;
    table.CreateBlendState=Blend; table.CreateSamplerState=Sampler;
    table.RSSetState=RasterSet; table.OMSetDepthStencilState=DepthSet; table.OMSetBlendState=BlendSet;
    table.PSSetSamplers=Samplers; table.PSSetShaderResources=Clear;
    rv.Release=Free<ID3D10RasterizerState>; dv.Release=Free<ID3D10DepthStencilState>;
    bv.Release=Free<ID3D10BlendState>; sv.Release=Free<ID3D10SamplerState>;
}
