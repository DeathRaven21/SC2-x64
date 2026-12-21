#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/Texture.h"

using namespace gpg::gal;
using U = uint32_t;
using gpg::Rect2i;
static IDirect3DDevice9Vtbl vt9{};
static IDirect3DDevice9 d9{&vt9};
static IDirect3DTexture9Vtbl tt9{};
static IDirect3DTexture9 tex9{&tt9};
static ID3D10DeviceVtbl vt10{};
static ID3D10Device d10{&vt10};
static ID3D10Texture2DVtbl tt10{};
static ID3D10Texture2D tex10{&tt10}, staging{&tt10};
static D3D10_TEXTURE2D_DESC desc;
static HRESULT lockResult, unlockResult;
static U pitch;
static void Require(bool b) { if (!b) std::abort(); }
static void* Pixels(U i) {
    uintptr_t high = sizeof(void*)==8 ? uintptr_t(0x123400000000ULL) : 0;
    return reinterpret_cast<void*>(high | i);
}
static void Print(const TextureLock& l) {
    U token = U(reinterpret_cast<uintptr_t>(l.pixels));
    Require(!l.pixels || l.pixels==Pixels(token));
    U a[]{l.flags,l.level,l.pitch,token};
    floats::Print(a);
}
static HRESULT STDMETHODCALLTYPE Lock(IDirect3DTexture9* t, UINT n, D3DLOCKED_RECT* out, const RECT* r, DWORD flags) {
    Require(t==&tex9);
    std::printf("L%u,%lx,",n,flags);
    if (r) floats::Print(*r);
    out->Pitch=int(pitch);
    out->pBits=Pixels(0x91);
    return lockResult;
}
static HRESULT STDMETHODCALLTYPE Unlock(IDirect3DTexture9* t, UINT n) {
    Require(t==&tex9);
    std::printf("U%u",n);
    return unlockResult;
}
static HRESULT STDMETHODCALLTYPE Bind(IDirect3DDevice9* d, DWORD stage, IDirect3DBaseTexture9* t) {
    Require(d==&d9 && t==reinterpret_cast<IDirect3DBaseTexture9*>(&tex9));
    std::printf("B%lx",stage);
    return S_OK;
}
static void STDMETHODCALLTYPE Desc(ID3D10Texture2D* t,D3D10_TEXTURE2D_DESC* p) {
    Require(t==&tex10);
    std::putchar('D');
    *p=desc;
}
static HRESULT STDMETHODCALLTYPE Create(ID3D10Device* d, const D3D10_TEXTURE2D_DESC* description,
                                        const D3D10_SUBRESOURCE_DATA* data, ID3D10Texture2D** out) {
    Require(d==&d10 && !data && !*out);
    floats::Print(*description);
    *out=&staging;
    return S_OK;
}
static void STDMETHODCALLTYPE Copy(ID3D10Device* d, ID3D10Resource* dst, ID3D10Resource* src) {
    Require(d==&d10 && dst==reinterpret_cast<ID3D10Resource*>(&staging) &&
            src==reinterpret_cast<ID3D10Resource*>(&tex10));
    std::putchar('C');
}
static HRESULT STDMETHODCALLTYPE Map(ID3D10Texture2D* t, UINT n, D3D10_MAP access, UINT flags, D3D10_MAPPED_TEXTURE2D* out) {
    Require(t==&tex10 || t==&staging);
    std::printf("M%u,%u,%u",n,U(access),flags);
    out->pData=Pixels(t==&tex10 ? 0x10 : 0x11);
    out->RowPitch=pitch;
    return lockResult;
}
static void STDMETHODCALLTYPE Unmap(ID3D10Texture2D* t, UINT n) {
    Require(t==&tex10 || t==&staging);
    std::printf("u%d%u",t==&staging,n);
}
static ULONG STDMETHODCALLTYPE Drop(ID3D10Texture2D* t) {
    Require(t==&staging);
    std::putchar('R');
    return 0;
}
static void Setup() {
    vt9.SetTexture=Bind;
    tt9.LockRect=Lock;
    tt9.UnlockRect=Unlock;
    vt10.CreateTexture2D=Create;
    vt10.CopyResource=Copy;
    tt10.GetDesc=Desc;
    tt10.Map=Map;
    tt10.Unmap=Unmap;
    tt10.Release=Drop;
}
