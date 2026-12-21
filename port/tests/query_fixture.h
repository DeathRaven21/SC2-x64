#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include "float_fixture.h"
#include "../include/gpg/GraphicsQuery.h"

using namespace gpg::gal;
using U = uint32_t;
static IDirect3DDevice9Vtbl deviceTable{};
static IDirect3DDevice9 device{&deviceTable};
static IDirect3DQuery9Vtbl queryTable{};
static IDirect3DQuery9 handle{&queryTable};
static HRESULT status;
static bool supported;
static void Check(bool b) { if (!b) std::abort(); }
static HRESULT STDMETHODCALLTYPE Create(IDirect3DDevice9* d, D3DQUERYTYPE type, IDirect3DQuery9** out) {
    Check(d==&device && !*out);
    std::printf("C%u",U(type));
    if (supported) *out=&handle;
    return supported ? S_OK : D3DERR_NOTAVAILABLE;
}
static HRESULT STDMETHODCALLTYPE Issue(IDirect3DQuery9* q, DWORD flags) {
    Check(q==&handle);
    std::printf("I%lu",flags);
    return status;
}
static HRESULT STDMETHODCALLTYPE Read(IDirect3DQuery9* q, void* p, DWORD n, DWORD flags) {
    Check(q==&handle);
    std::printf("G%lu,%lu,%d",flags,n,p!=nullptr);
    if (p && n>=4) *static_cast<U*>(p)=0x7b86225c;
    return status;
}
static ULONG STDMETHODCALLTYPE Release(IDirect3DQuery9* q) {
    Check(q==&handle);
    std::putchar('R');
    return 0;
}
