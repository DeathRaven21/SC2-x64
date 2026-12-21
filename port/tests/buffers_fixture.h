#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/BuffersD3D.h"
using U = uint32_t;
using namespace gpg::gal;

static IDirect3DDevice9Vtbl d9v{};
static IDirect3DDevice9 d9{&d9v};
static IDirect3DIndexBuffer9Vtbl i9v{};
static IDirect3DIndexBuffer9 i9{&i9v};
static IDirect3DVertexBuffer9Vtbl v9v{};
static IDirect3DVertexBuffer9 v9{&v9v};
static ID3D10DeviceVtbl d10v{};
static ID3D10Device d10{&d10v};
static ID3D10BufferVtbl b10v{};
static ID3D10Buffer b10[4];
static unsigned char data[1024];
static U seq, fail;
static HRESULT result;

static void Check(bool condition) { if (!condition) std::abort(); }
static void Offset(void* p) {
    std::printf("p%d",p ? int(static_cast<unsigned char*>(p)-data) : -1);
}
static void Context(const IndexBufferContext& c) {
    U words[]{c.format,c.count,c.usage,U(c.flag)};
    floats::Print(words);
}
static void Context(const VertexBufferContext& c) {
    U words[]{c.type,c.usage,c.count,c.stride,U(c.flag)};
    floats::Print(words);
}
static HRESULT STDMETHODCALLTYPE Index(IDirect3DDevice9* p,UINT n,DWORD u,D3DFORMAT f,D3DPOOL pool,
                                        IDirect3DIndexBuffer9** out,HANDLE* shared) {
    Check(p==&d9 && !*out && !shared);
    std::printf("I%x,%lx,%u,%u",n,u,U(f),U(pool));
    if (fail&1) return E_FAIL;
    *out=&i9;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Vertex(IDirect3DDevice9* p,UINT n,DWORD u,DWORD f,D3DPOOL pool,
                                         IDirect3DVertexBuffer9** out,HANDLE* shared) {
    Check(p==&d9 && !*out && !shared);
    std::printf("V%x,%lx,%lu,%u",n,u,f,U(pool));
    if (fail&2) return E_FAIL;
    *out=&v9;
    return S_OK;
}
template<class T> static HRESULT STDMETHODCALLTYPE Lock(T* p,UINT offset,UINT n,void** out,DWORD flags) {
    Check((void*)p==&i9 || (void*)p==&v9);
    std::printf("L%u,%x,%lx",offset,n,flags);
    *out=data+offset;
    return result;
}
template<class T> static HRESULT STDMETHODCALLTYPE Unlock(T*) { std::putchar('U'); return result; }
template<class T> static ULONG STDMETHODCALLTYPE Drop(T* p) {
    std::putchar((void*)p==&i9 ? 'i' : 'v');
    return 0;
}
static HRESULT STDMETHODCALLTYPE Create(ID3D10Device* p,const D3D10_BUFFER_DESC* d,
                                        const D3D10_SUBRESOURCE_DATA* init,ID3D10Buffer** out) {
    Check(p==&d10 && !init && !*out && seq<4);
    floats::Print(*d);
    U slot=seq++;
    if (fail&(4u<<slot)) return E_FAIL;
    *out=&b10[slot];
    return S_OK;
}
static ULONG STDMETHODCALLTYPE AddDev(ID3D10Device* p) {
    Check(p==&d10);
    std::putchar('+');
    return 2;
}
static ULONG STDMETHODCALLTYPE DropDev(ID3D10Device* p) {
    Check(p==&d10);
    std::putchar('-');
    return 1;
}
static ULONG STDMETHODCALLTYPE DropBuffer(ID3D10Buffer* b) {
    std::printf("r%u",unsigned(b-b10));
    return 0;
}
static HRESULT STDMETHODCALLTYPE Map(ID3D10Buffer* b,D3D10_MAP mode,UINT flags,void** out) {
    std::printf("M%u,%u,%u",unsigned(b-b10),U(mode),flags);
    *out=data;
    return result;
}
static void STDMETHODCALLTYPE Unmap(ID3D10Buffer* b) { std::printf("u%u",unsigned(b-b10)); }
static void STDMETHODCALLTYPE Copy(ID3D10Device* p,ID3D10Resource* dst,UINT l,UINT x,UINT y,UINT z,
                                    ID3D10Resource* src,UINT s,const D3D10_BOX* box) {
    Check(p==&d10 && !(l|x|y|z|s) && !box);
    std::printf("c%u,%u",unsigned(reinterpret_cast<ID3D10Buffer*>(dst)-b10),
                unsigned(reinterpret_cast<ID3D10Buffer*>(src)-b10));
}
static void Setup() {
    d9v.CreateIndexBuffer=Index;
    d9v.CreateVertexBuffer=Vertex;
    i9v.Lock=Lock;
    i9v.Unlock=Unlock;
    i9v.Release=Drop;
    v9v.Lock=Lock;
    v9v.Unlock=Unlock;
    v9v.Release=Drop;
    d10v.CreateBuffer=Create;
    d10v.AddRef=AddDev;
    d10v.Release=DropDev;
    d10v.CopySubresourceRegion=Copy;
    b10v.Release=DropBuffer;
    b10v.Map=Map;
    b10v.Unmap=Unmap;
    for (auto& b:b10) b.lpVtbl=&b10v;
}
