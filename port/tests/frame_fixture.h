#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/FrameCommands.h"

using namespace gpg::gal;
using U = uint32_t;
static IDirect3DDevice9Vtbl vt9{};
static IDirect3DDevice9 d9{&vt9};
static IDirect3DTexture9Vtbl vtTexture{};
static IDirect3DTexture9 texture{&vtTexture};
static IDirect3DSurface9Vtbl vtSurface{};
static IDirect3DSurface9 surface{&vtSurface};
static IDirect3DQuery9Vtbl vtQuery{};
static IDirect3DQuery9 query{&vtQuery};
static ID3D10DeviceVtbl vt10{};
static ID3D10Device d10{&vt10};
static IDXGISwapChainVtbl vtSwap{};
static IDXGISwapChain swaps[6];
static std::vector<IDXGISwapChain*> chains;

static int pending;
static HRESULT result;
static bool hasSurface;
static Viewport fromDriver;
static void Require(bool b) { if (!b) std::abort(); }
static HRESULT STDMETHODCALLTYPE Begin(IDirect3DDevice9* d) {
    Require(d==&d9);
    std::putchar('B');
    return result;
}
static HRESULT STDMETHODCALLTYPE End(IDirect3DDevice9* d) {
    Require(d==&d9);
    std::putchar('E');
    return result;
}
static HRESULT STDMETHODCALLTYPE Stream(IDirect3DDevice9* d, UINT i, IDirect3DVertexBuffer9* b, UINT off, UINT stride) {
    Require(d==&d9 && !i && !b && !off && !stride);
    std::putchar('U');
    return result;
}
static HRESULT STDMETHODCALLTYPE Issue(IDirect3DQuery9* q, DWORD flags) {
    Require(q==&query);
    std::printf("i%lu",flags);
    return result;
}
static HRESULT STDMETHODCALLTYPE GetData(IDirect3DQuery9* q, void* data, DWORD n, DWORD flags) {
    Require(q==&query && !data && !n && pending>=0);
    std::printf("q%lu",flags);
    return pending-- > 0 ? S_FALSE : result;
}
static HRESULT STDMETHODCALLTYPE Present9(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND h, const RGNDATA* r) {
    Require(d==&d9 && !a && !b && !h && !r);
    std::putchar('P');
    return result;
}
static HRESULT STDMETHODCALLTYPE Surface(IDirect3DTexture9* t, UINT level, IDirect3DSurface9** out) {
    Require(t==&texture && !level && !*out);
    if (hasSurface) *out=&surface;
    std::putchar('S');
    return result;
}
static ULONG STDMETHODCALLTYPE Drop(IDirect3DSurface9* s) {
    Require(s==&surface);
    std::putchar('R');
    return 1;
}
static HRESULT STDMETHODCALLTYPE Cursor(IDirect3DDevice9* d, UINT x, UINT y, IDirect3DSurface9* s) {
    Require(d==&d9 && (!s || s==&surface));
    std::printf("C%08x%08x%d",x,y,s!=nullptr);
    return result;
}
static BOOL STDMETHODCALLTYPE Show(IDirect3DDevice9* d, BOOL visible) {
    Require(d==&d9);
    std::printf("V%d",visible);
    return FALSE;
}
static HRESULT STDMETHODCALLTYPE Set9(IDirect3DDevice9* d, const D3DVIEWPORT9* v) {
    Require(d==&d9);
    floats::Print(*v);
    return result;
}
static HRESULT STDMETHODCALLTYPE Get9(IDirect3DDevice9* d, D3DVIEWPORT9* v) {
    Require(d==&d9);
    if (SUCCEEDED(result) || hasSurface) std::memcpy(v,&fromDriver,sizeof *v);
    return result;
}
static void STDMETHODCALLTYPE Set10(ID3D10Device* d, UINT n, const D3D10_VIEWPORT* v) {
    Require(d==&d10 && n==1);
    floats::Print(*v);
}
static void STDMETHODCALLTYPE Get10(ID3D10Device* d, UINT* n, D3D10_VIEWPORT* v) {
    Require(d==&d10 && *n==1);
    std::memcpy(v,&fromDriver,sizeof *v);
    *n=hasSurface;
}
static HRESULT STDMETHODCALLTYPE Present10(IDXGISwapChain* s, UINT sync, UINT flags) {
    std::printf("p%u,%u,%u",unsigned(s-swaps),sync,flags);
    return result;
}

static void Setup() {
    vt9.BeginScene=Begin;
    vt9.EndScene=End;
    vt9.SetStreamSource=Stream;
    vt9.Present=Present9;
    vt9.SetCursorProperties=Cursor;
    vt9.ShowCursor=Show;
    vt9.SetViewport=Set9;
    vt9.GetViewport=Get9;
    vtQuery.Issue=Issue;
    vtQuery.GetData=GetData;
    vtTexture.GetSurfaceLevel=Surface;
    vtSurface.Release=Drop;
    vt10.RSSetViewports=Set10;
    vt10.RSGetViewports=Get10;
    vtSwap.Present=Present10;
    for (auto& s : swaps) s.lpVtbl=&vtSwap;
}
