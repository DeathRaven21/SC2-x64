#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include "float_fixture.h"
#include "../include/gpg/DeviceResources.h"
using namespace gpg::gal;
using U = uint32_t;
static IDirect3DDevice9Vtbl dt{};
static IDirect3DDevice9 d{&dt};
static IDirect3DIndexBuffer9Vtbl it{};
static IDirect3DIndexBuffer9 indices[32];
static IDirect3DVertexBuffer9Vtbl vt{};
static IDirect3DVertexBuffer9 vertices[32];
static IDirect3DBaseTexture9Vtbl tt{};
static IDirect3DBaseTexture9 textures[32];
static HRESULT status;
static ULONG STDMETHODCALLTYPE DropIndex(IDirect3DIndexBuffer9* q) {
    std::printf("i%u",unsigned(q-indices));
    return 0;
}
static ULONG STDMETHODCALLTYPE DropVertex(IDirect3DVertexBuffer9* q) {
    std::printf("v%u",unsigned(q-vertices));
    return 0;
}
static ULONG STDMETHODCALLTYPE DropTexture(IDirect3DBaseTexture9* q) {
    std::printf("t%u",unsigned(q-textures));
    return 0;
}
static HRESULT STDMETHODCALLTYPE Level(IDirect3DDevice9* p) {
    if (p!=&d) std::abort();
    std::putchar('L');
    return status;
}
