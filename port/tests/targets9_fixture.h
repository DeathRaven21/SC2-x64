#pragma once
#include "targets_fixture.h"
static IDirect3DDevice9Vtbl dv{};
static IDirect3DDevice9 device{&dv};
static IDirect3DTexture9Vtbl tv{};
static IDirect3DTexture9 textures[2];
static IDirect3DSurface9Vtbl sv{};
static IDirect3DSurface9 surfaces[9];
static IDirect3DCubeTexture9Vtbl cv{};
static IDirect3DCubeTexture9 cube{&cv};

static int SurfaceId(IDirect3DSurface9* p) { return p ? int(p-surfaces) : -1; }
static int TextureId(IDirect3DTexture9* p) { return p ? int(p-textures) : -1; }
static HRESULT STDMETHODCALLTYPE Evict(IDirect3DDevice9* d) {
    Check(d==&device);
    std::putchar('m');
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateSurface(IDirect3DDevice9* d,UINT w,UINT h,D3DFORMAT f,
                                              D3DMULTISAMPLE_TYPE m,DWORD quality,BOOL lock,
                                              IDirect3DSurface9** out,HANDLE* shared) {
    Check(d==&device && !*out && !shared);
    std::printf("C%x,%x,%x,%x,%lx,%d ",w,h,U(f),U(m),quality,lock);
    *out=surfaces+1;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateDepth(IDirect3DDevice9* d,UINT w,UINT h,D3DFORMAT f,
                                            D3DMULTISAMPLE_TYPE m,DWORD quality,BOOL discard,
                                            IDirect3DSurface9** out,HANDLE* shared) {
    Check(d==&device && !*out && !shared);
    std::printf("D%x,%x,%x,%x,%lx,%d ",w,h,U(f),U(m),quality,discard);
    if (fail&1) return E_FAIL;
    *out=surfaces+2;
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateTexture(IDirect3DDevice9* d,UINT w,UINT h,UINT n,DWORD u,D3DFORMAT f,
                                              D3DPOOL pool,IDirect3DTexture9** out,HANDLE* shared) {
    Check(d==&device && !*out && !shared);
    std::printf("T%x,%x,%u,%lx,%x,%u ",w,h,n,u,U(f),U(pool));
    *out=textures+(u==D3DUSAGE_DEPTHSTENCIL);
    return result;
}
static HRESULT STDMETHODCALLTYPE CreateCube(IDirect3DDevice9* d,UINT w,UINT n,DWORD u,D3DFORMAT f,
                                           D3DPOOL pool,IDirect3DCubeTexture9** out,HANDLE* shared) {
    Check(d==&device && !*out && !shared);
    std::printf("Q%x,%u,%lx,%x,%u ",w,n,u,U(f),U(pool));
    *out=&cube;
    return result;
}
static HRESULT STDMETHODCALLTYPE Level(IDirect3DTexture9* t,UINT index,IDirect3DSurface9** out) {
    Check(!index && !*out);
    int i=TextureId(t);
    std::printf("L%d",i);
    if (fail&(2u<<i)) return E_FAIL;
    *out=surfaces+1+i;
    return (fail&(8u<<i)) ? E_FAIL : S_OK;
}
static HRESULT STDMETHODCALLTYPE Face(IDirect3DCubeTexture9* t,D3DCUBEMAP_FACES f,UINT level,IDirect3DSurface9** out) {
    Check(t==&cube && !*out && !level && U(f)<6);
    std::printf("F%u",U(f));
    if (fail&(32u<<f)) return E_FAIL;
    *out=surfaces+3+f;
    return result;
}
static HRESULT STDMETHODCALLTYPE Desc(IDirect3DSurface9* s,D3DSURFACE_DESC* out) {
    std::printf("S%d",SurfaceId(s));
    *out={};
    out->Width=width; out->Height=height;
    return result;
}
static HRESULT STDMETHODCALLTYPE GetDC9(IDirect3DSurface9* s,HDC* out) {
    Check(!*out);
    std::printf("G%d",SurfaceId(s));
    if (fail&2048) return E_FAIL;
    *out=reinterpret_cast<HDC>(s);
    return result;
}
static HRESULT STDMETHODCALLTYPE Bind(IDirect3DDevice9* d,DWORD stage,IDirect3DBaseTexture9* t) {
    Check(d==&device);
    std::printf("B%lx,%d ",stage,TextureId(reinterpret_cast<IDirect3DTexture9*>(t)));
    return result;
}
static HRESULT STDMETHODCALLTYPE SetColor(IDirect3DDevice9* d,DWORD slot,IDirect3DSurface9* s) {
    Check(d==&device);
    std::printf("A%lu,%d ",slot,SurfaceId(s));
    return result;
}
static HRESULT STDMETHODCALLTYPE SetDepth(IDirect3DDevice9* d,IDirect3DSurface9* s) {
    Check(d==&device);
    std::printf("Z%d",SurfaceId(s));
    return result;
}
static ULONG STDMETHODCALLTYPE DropSurface(IDirect3DSurface9* s) {
    std::printf("s%d",SurfaceId(s)); return 0;
}
static ULONG STDMETHODCALLTYPE DropTexture(IDirect3DTexture9* t) {
    std::printf("t%d",TextureId(t)); return 0;
}
static ULONG STDMETHODCALLTYPE DropCube(IDirect3DCubeTexture9* t) {
    Check(t==&cube); std::putchar('q'); return 0;
}
static void Setup() {
    dv.EvictManagedResources=Evict;
    dv.CreateRenderTarget=CreateSurface; dv.CreateDepthStencilSurface=CreateDepth;
    dv.CreateTexture=CreateTexture; dv.CreateCubeTexture=CreateCube;
    dv.SetTexture=Bind; dv.SetRenderTarget=SetColor; dv.SetDepthStencilSurface=SetDepth;
    tv.GetSurfaceLevel=Level; tv.Release=DropTexture;
    cv.GetCubeMapSurface=Face; cv.Release=DropCube;
    sv.GetDesc=Desc; sv.GetDC=GetDC9; sv.Release=DropSurface;
    for (auto& t : textures) t.lpVtbl=&tv;
    for (auto& s : surfaces) s.lpVtbl=&sv;
}
