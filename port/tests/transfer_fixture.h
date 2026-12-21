#pragma once
#define CINTERFACE
#include "../include/gpg/ImageTransfer.h"
#include "float_fixture.h"

using namespace gpg::gal;
using U = uint32_t;
static IDirect3DDevice9Vtbl vt9{};
static IDirect3DDevice9 d9{&vt9};
static IDirect3DTexture9Vtbl tex9vt{};
static IDirect3DTexture9 a9{&tex9vt},b9{&tex9vt};
static IDirect3DSurface9Vtbl sv{};
static IDirect3DSurface9 sa{&sv},sb{&sv};
static ID3D10DeviceVtbl vt10{};
static ID3D10Device d10{&vt10};
static ID3D10Texture2D a10{},b10{};
static ID3D10ResourceVtbl rt{};
static ID3D10Resource decoded{&rt};
static ID3D10Texture2DVtbl ct{};
static ID3D10Texture2D converted{&ct};
static ID3D10BlobVtbl bt{};
static ID3D10Blob blob{&bt};
static ID3D10EffectVtbl et{};
static ID3D10Effect effect{&et};
static ID3D10EffectTechniqueVtbl tt{};
static ID3D10EffectTechnique technique{&tt};
static ID3D10EffectVariableVtbl vt{};
static ID3D10EffectVariable var{&vt};
static ID3D10EffectShaderResourceVariableVtbl st{};
static ID3D10EffectShaderResourceVariable shader{&st};
static ID3D10EffectPassVtbl pt{};
static ID3D10EffectPass pass{&pt};
static ID3D10Buffer vb{};
static ID3D10InputLayout layout{};
static ID3D10RenderTargetView target{};
static ID3D10ShaderResourceView view{};
static ID3D10RenderTargetViewVtbl oldColorTable{};
static ID3D10DepthStencilViewVtbl oldDepthTable{};
static ID3D10RenderTargetView oldColor{&oldColorTable};
static ID3D10DepthStencilView oldDepth{&oldDepthTable};
static D3D10_VIEWPORT viewport;
static U passes, savedRefs;
static char bytes[25];
static void Check(bool c) { if (!c) std::abort(); }
static void Area(const RECT* r) {
    if (r) floats::Print(*r);
    else std::putchar('-');
}

static HRESULT STDMETHODCALLTYPE GetSurface(IDirect3DTexture9* t,UINT n,IDirect3DSurface9** out) {
    Check(!n && (t==&a9 || t==&b9));
    *out=t==&a9 ? &sa : &sb;
    std::putchar(t==&a9 ? 'a' : 'b');
    return S_OK;
}
static ULONG STDMETHODCALLTYPE Drop(IDirect3DSurface9* p) {
    Check(p==&sa || p==&sb);
    std::putchar(p==&sa ? 'A' : 'B');
    return 0;
}
static HRESULT WINAPI Load(IDirect3DSurface9* dst,const PALETTEENTRY* a,const RECT* to,
                           IDirect3DSurface9* src,const PALETTEENTRY* b,const RECT* from,DWORD f,D3DCOLOR c) {
    Check(src==&sa && dst==&sb && !a && !b && !c);
    std::printf("l%lx",f);
    Area(from); Area(to);
    return E_FAIL;
}
static HRESULT WINAPI Filter(IDirect3DBaseTexture9* dst,const PALETTEENTRY* p,UINT n,DWORD f) {
    Check((void*)dst==&b9 && !p && !n);
    std::printf("f%lx",f);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Stretch(IDirect3DDevice9* d,IDirect3DSurface9* src,const RECT* from,
                                         IDirect3DSurface9* dst,const RECT* to,D3DTEXTUREFILTERTYPE f) {
    Check(d==&d9 && src==&sa && dst==&sb);
    std::printf("s%u",U(f));
    Area(from); Area(to);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Readback(IDirect3DDevice9* d,IDirect3DSurface9* src,IDirect3DSurface9* dst) {
    Check(d==&d9 && src==&sa && dst==&sb);
    std::putchar('r');
    return E_FAIL;
}
static HRESULT STDMETHODCALLTYPE Update(IDirect3DDevice9* d,IDirect3DBaseTexture9* src,IDirect3DBaseTexture9* dst) {
    Check(d==&d9 && (void*)src==&a9 && (void*)dst==&b9);
    std::putchar('u');
    return S_OK;
}

static void STDMETHODCALLTYPE Region(ID3D10Device* d,ID3D10Resource* dst,UINT sub,UINT x,UINT y,UINT z,
                                      ID3D10Resource* src,UINT n,const D3D10_BOX* box) {
    Check(d==&d10 && (void*)dst==&b10 && (void*)src==&a10 && !sub && !z && !n);
    std::printf("R%x,%x",x,y);
    if (box) floats::Print(*box);
}
static void STDMETHODCALLTYPE Copy(ID3D10Device* d,ID3D10Resource* dst,ID3D10Resource* src) {
    Check(d==&d10 && (void*)dst==&b10 && ((void*)src==&a10 || (void*)src==&converted));
    std::putchar((void*)src==&a10 ? 'C' : 'c');
}
static HRESULT WINAPI Create(SIZE_T n,ID3D10Blob** p) {
    Check(!n);
    std::putchar('0');
    *p=nullptr;
    return E_FAIL;
}
static HRESULT WINAPI Encode(ID3D10Resource* r,U f,ID3D10Blob** p) {
    Check((void*)r==&a10 && f==4);
    *p=&blob;
    std::putchar('e');
    return S_OK;
}
static SIZE_T STDMETHODCALLTYPE Size(ID3D10Blob*) { std::putchar('z'); return sizeof bytes; }
static void* STDMETHODCALLTYPE Pointer(ID3D10Blob*) { std::putchar('p'); return bytes; }
static HRESULT WINAPI Decode(ID3D10Device* d,const void* p,size_t n,void* info,void* pump,ID3D10Resource** out) {
    Check(d==&d10 && p==bytes && n==sizeof bytes && !pump && !*out && info);
    auto* options=static_cast<ImageOptions10*>(info);
    Check(!options->sourceInfo);
    U words[12];
    std::memcpy(words,info,sizeof words);
    floats::Print(words);
    *out=&decoded;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Find(ID3D10Resource* r,REFIID id,void** out) {
    Check(r==&decoded && id.Data1==0x9b7e4c04);
    *out=&converted;
    std::putchar('Q');
    return S_OK;
}
template<class T> static ULONG STDMETHODCALLTYPE Release(T* p) {
    if ((void*)p==&decoded) std::putchar('d');
    else if ((void*)p==&converted) std::putchar('t');
    else if ((void*)p==&blob) std::putchar('b');
    else if ((void*)p==&oldColor || (void*)p==&oldDepth) { Check(savedRefs); --savedRefs; }
    else std::abort();
    return 0;
}

static void STDMETHODCALLTYPE SaveViewport(ID3D10Device* d,UINT* n,D3D10_VIEWPORT* v) {
    Check(d==&d10 && *n==1);
    *v=viewport;
    std::putchar('G');
}
static void STDMETHODCALLTYPE SetViewport(ID3D10Device* d,UINT n,const D3D10_VIEWPORT* v) {
    Check(d==&d10 && n==1);
    floats::Print(*v);
}
static void STDMETHODCALLTYPE SaveTargets(ID3D10Device* d,UINT n,ID3D10RenderTargetView** t,ID3D10DepthStencilView** z) {
    Check(d==&d10 && n==1);
    *t=&oldColor;
    *z=&oldDepth;
    savedRefs+=2;
    std::putchar('O');
}
static void STDMETHODCALLTYPE SetTargets(ID3D10Device* d,UINT n,ID3D10RenderTargetView* const* t,ID3D10DepthStencilView* z) {
    Check(d==&d10 && n==1);
    if (*t==&oldColor && z==&oldDepth) std::putchar('X');
    else if (*t==&target && !z) std::putchar('T');
    else std::abort();
}
static void STDMETHODCALLTYPE Layout(ID3D10Device* d,ID3D10InputLayout* l) {
    Check(d==&d10 && l==&layout);
    std::putchar('i');
}
static void STDMETHODCALLTYPE Vertices(ID3D10Device* d,UINT slot,UINT n,ID3D10Buffer* const* p,
                                       const UINT* stride,const UINT* offset) {
    Check(d==&d10 && n==1 && *p==&vb);
    std::printf("v%u,%u,%u",slot,*stride,*offset);
}
static void STDMETHODCALLTYPE Topology(ID3D10Device* d,D3D10_PRIMITIVE_TOPOLOGY type) {
    Check(d==&d10);
    std::printf("P%u",U(type));
}
static HRESULT STDMETHODCALLTYPE Describe(ID3D10EffectTechnique* t,D3D10_TECHNIQUE_DESC* desc) {
    Check(t==&technique);
    desc->Passes=passes;
    std::putchar('N');
    return S_OK;
}
static ID3D10EffectVariable* STDMETHODCALLTYPE Lookup(ID3D10Effect* e,const char* name) {
    Check(e==&effect);
    std::printf("[%s]",name);
    return &var;
}
static ID3D10EffectShaderResourceVariable* STDMETHODCALLTYPE AsShader(ID3D10EffectVariable* v) {
    Check(v==&var);
    std::putchar('h');
    return &shader;
}
static HRESULT STDMETHODCALLTYPE Resource(ID3D10EffectShaderResourceVariable* v,ID3D10ShaderResourceView* s) {
    Check(v==&shader && s==&view);
    std::putchar('S');
    return E_FAIL;
}
static ID3D10EffectPass* STDMETHODCALLTYPE Pass(ID3D10EffectTechnique* t,UINT index) {
    Check(t==&technique);
    std::printf("p%u",index);
    return &pass;
}
static HRESULT STDMETHODCALLTYPE ApplyPass(ID3D10EffectPass* p,UINT flags) {
    Check(p==&pass && !flags);
    std::putchar('F');
    return S_OK;
}
static void STDMETHODCALLTYPE Draw(ID3D10Device* d,UINT n,UINT start) {
    Check(d==&d10);
    std::printf("D%u,%u",n,start);
}
static void Setup() {
    vt9.StretchRect=Stretch;
    vt9.GetRenderTargetData=Readback;
    vt9.UpdateTexture=Update;
    tex9vt.GetSurfaceLevel=GetSurface;
    sv.Release=Drop;
    vt10.CopySubresourceRegion=Region;
    vt10.CopyResource=Copy;
    vt10.RSGetViewports=SaveViewport;
    vt10.RSSetViewports=SetViewport;
    vt10.OMGetRenderTargets=SaveTargets;
    vt10.OMSetRenderTargets=SetTargets;
    vt10.IASetInputLayout=Layout;
    vt10.IASetVertexBuffers=Vertices;
    vt10.IASetPrimitiveTopology=Topology;
    vt10.Draw=Draw;
    bt.GetBufferSize=Size;
    bt.GetBufferPointer=Pointer;
    bt.Release=Release;
    rt.QueryInterface=Find;
    rt.Release=Release;
    ct.Release=Release;
    oldColorTable.Release=Release;
    oldDepthTable.Release=Release;
    tt.GetDesc=Describe;
    tt.GetPassByIndex=Pass;
    et.GetVariableByName=Lookup;
    pt.Apply=ApplyPass;
    vt.AsShaderResource=AsShader;
    st.SetResource=Resource;
}
