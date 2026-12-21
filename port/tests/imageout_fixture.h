#pragma once
#define CINTERFACE
#include "../include/gpg/ImageExport.h"
#include "float_fixture.h"

using U = uint32_t;
using namespace gpg::gal;
static ID3DXBufferVtbl vt9{};
static ID3DXBuffer buf9{&vt9};
static ID3D10BlobVtbl vt10{};
static ID3D10Blob buf10{&vt10};
static IDirect3DTexture9Vtbl texvt{};
static IDirect3DTexture9 tex{&texvt};
static IDirect3DSurface9Vtbl surfvt{};
static IDirect3DSurface9 surf{&surfvt};
static IDirect3DCubeTexture9 cube{};
static ID3D10Texture2D texture10{},surface10{};
static char bytes[767];
static U countBytes;
static HRESULT result;
static void Check(bool c) { if (!c) std::abort(); }

template<class B> static void* STDMETHODCALLTYPE Pointer(B* b) {
    Check((void*)b==&buf9 || (void*)b==&buf10);
    std::putchar('p');
    return bytes;
}
template<class B> static ULONG STDMETHODCALLTYPE Drop(B* b) {
    if ((void*)b==&surf) std::putchar('s');
    else if ((void*)b==&buf9) std::putchar('b');
    else if ((void*)b==&buf10) std::putchar('B');
    else std::abort();
    return 0;
}
static DWORD STDMETHODCALLTYPE Size9(ID3DXBuffer*) { std::putchar('z'); return countBytes; }
static SIZE_T STDMETHODCALLTYPE Size10(ID3D10Blob*) { std::putchar('Z'); return countBytes; }
static HRESULT STDMETHODCALLTYPE Level(IDirect3DTexture9* p,UINT n,IDirect3DSurface9** out) {
    Check(!n && p==&tex);
    std::putchar('L');
    *out=&surf;
    return S_OK;
}
static HRESULT WINAPI Create9(DWORD n,ID3DXBuffer** b) {
    Check(!n);
    std::putchar('a');
    *b=nullptr;
    return E_FAIL;
}
static HRESULT WINAPI Create10(SIZE_T n,ID3D10Blob** b) {
    Check(!n);
    std::putchar('A');
    *b=nullptr;
    return E_FAIL;
}
static HRESULT WINAPI Memory9(ID3DXBuffer** dest,D3DXIMAGE_FILEFORMAT f,IDirect3DSurface9* s,
                               const PALETTEENTRY* palette,const RECT* area) {
    Check(!*dest && s==&surf && !palette && !area);
    *dest=&buf9;
    std::printf("m%u",U(f));
    return result;
}
static HRESULT WINAPI Memory10(ID3D10Resource* r,U f,ID3D10Blob** b) {
    Check((void*)r==&texture10 && !*b);
    *b=&buf10;
    std::printf("M%u",f);
    return result;
}
static HRESULT WINAPI Wide(const WCHAR* path,D3DXIMAGE_FILEFORMAT f,IDirect3DSurface9* s,
                           const PALETTEENTRY* palette,const RECT* area) {
    Check(s==&surf && !palette && !area);
    std::printf("W%u ",U(f));
    for (;*path;++path) std::printf("%04x",U(*path));
    return result;
}
static HRESULT WINAPI File9(const char* path,D3DXIMAGE_FILEFORMAT f,IDirect3DSurface9* s,
                            const PALETTEENTRY* palette,const RECT* area) {
    Check(s==&surf && !palette && !area);
    std::printf("F%u %s ",U(f),path);
    return result;
}
static HRESULT WINAPI Cube9(const char* path,D3DXIMAGE_FILEFORMAT f,IDirect3DBaseTexture9* s,const PALETTEENTRY* pal) {
    Check((void*)s==&cube && !pal);
    std::printf("C%u %s ",U(f),path);
    return result;
}
static HRESULT WINAPI File10(ID3D10Resource* r,U f,const char* path) {
    Check((void*)r==&surface10 || (void*)r==&texture10);
    std::printf("f%u %s %d",f,path,(void*)r==&surface10);
    return result;
}
static void Setup() {
    vt9.Release=Drop;
    vt10.Release=Drop;
    vt9.GetBufferPointer=Pointer;
    vt10.GetBufferPointer=Pointer;
    vt9.GetBufferSize=Size9;
    vt10.GetBufferSize=Size10;
    texvt.GetSurfaceLevel=Level;
    surfvt.Release=Drop;
}
static void Dump(const char* p,U n,const char* original) {
    U hash=2166136261;
    for (U i=0;i<n;++i) hash=(hash^static_cast<unsigned char>(p[i]))*16777619;
    std::printf("(%u,%08x,%d)",n,hash,p==original);
}
