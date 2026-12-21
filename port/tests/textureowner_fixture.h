#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/TextureD3D.h"

using namespace gpg::gal;
using U = uint32_t;

static IDirect3DTexture9Vtbl vt9{};
static IDirect3DTexture9 t9{&vt9};
static ID3D10Texture2DVtbl vt10{};
static ID3D10Texture2D t10{&vt10};
static ID3D10ShaderResourceViewVtbl vtView{};
static ID3D10ShaderResourceView view{&vtView};
static D3D10_TEXTURE2D_DESC desc;
static unsigned char pixels[256];
static void Check(bool b) { if (!b) std::abort(); }
static ULONG STDMETHODCALLTYPE Drop9(IDirect3DTexture9* p) {
    Check(p==&t9);
    std::putchar('R');
    return 0;
}
static HRESULT STDMETHODCALLTYPE Lock(IDirect3DTexture9* p,UINT level,D3DLOCKED_RECT* out,const RECT*,DWORD) {
    Check(p==&t9);
    std::printf("L%u",level);
    out->Pitch=16;
    out->pBits=pixels;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Unlock(IDirect3DTexture9* p,UINT level) {
    Check(p==&t9);
    std::printf("U%u",level);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE Drop10(ID3D10Texture2D* p) {
    Check(p==&t10);
    std::putchar('T');
    return 0;
}
static ULONG STDMETHODCALLTYPE DropView(ID3D10ShaderResourceView* p) {
    Check(p==&view);
    std::putchar('V');
    return 0;
}
static void STDMETHODCALLTYPE GetDesc(ID3D10Texture2D* p,D3D10_TEXTURE2D_DESC* out) {
    Check(p==&t10);
    std::putchar('D');
    *out=desc;
}
static const char data[]="test bytes to release";
static void Fields(U source,const char* name,U owners,U length,const U* options) {
    std::printf("[%u %s %u %u]",source,name,owners,length);
    for (int i=0;i<8;++i) floats::Print(options[i]);
}
