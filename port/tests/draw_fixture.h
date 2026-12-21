#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include "float_fixture.h"
#include "../include/gpg/DrawCommands.h"

using namespace gpg::gal;
using U = uint32_t;
static HRESULT result;
static IDirect3DDevice9Vtbl vt9{};
static IDirect3DDevice9 d9{&vt9};
static ID3D10DeviceVtbl vt10{};
static ID3D10Device d10{&vt10};
static uintptr_t TokenValue(U id) {
    constexpr uintptr_t high = sizeof(void*) == 8 ? uintptr_t(0x234500000000ULL) : 0;
    return id ? high | id : 0;
}
template<class T> static T* Token(U id) { return reinterpret_cast<T*>(TokenValue(id)); }
static U Id(const void* p) {
    auto raw = reinterpret_cast<uintptr_t>(p);
    if (raw != TokenValue(U(raw))) std::abort();
    return U(raw);
}
template<class... T> static HRESULT Emit(const void* device, U code, T... args) {
    if (device != (code < 20 ? static_cast<void*>(&d9) : static_cast<void*>(&d10))) std::abort();
    U words[]{code,U(args)...};
    floats::Print(words);
    return result;
}
static HRESULT STDMETHODCALLTYPE TraceSetRenderTarget(IDirect3DDevice9* p, DWORD slot, IDirect3DSurface9* s) {
    return Emit(p,1,slot,Id(s));
}
static HRESULT STDMETHODCALLTYPE TraceSetDepthStencilSurface(IDirect3DDevice9* p, IDirect3DSurface9* s) {
    return Emit(p,2,Id(s));
}
static HRESULT STDMETHODCALLTYPE TraceClear(IDirect3DDevice9* p, DWORD n, const D3DRECT* rect, DWORD flags, D3DCOLOR c,
                   float z, DWORD stencil) {
    return Emit(p,3,n,Id(rect),flags,c,floats::Bits(z),stencil);
}
static HRESULT STDMETHODCALLTYPE TraceSetVertexDeclaration(IDirect3DDevice9* p, IDirect3DVertexDeclaration9* layout) {
    return Emit(p,4,Id(layout));
}
static HRESULT STDMETHODCALLTYPE TraceSetStreamSource(IDirect3DDevice9* p, UINT slot, IDirect3DVertexBuffer9* v, UINT off, UINT stride) {
    return Emit(p,5,slot,Id(v),off,stride);
}
static HRESULT STDMETHODCALLTYPE TraceSetStreamSourceFreq(IDirect3DDevice9* p, UINT s, UINT freq) {
    return Emit(p,6,s,freq);
}
static HRESULT STDMETHODCALLTYPE TraceSetIndices(IDirect3DDevice9* p, IDirect3DIndexBuffer9* b) {
    return Emit(p,7,Id(b));
}
static HRESULT STDMETHODCALLTYPE TraceDrawPrimitive(IDirect3DDevice9* p, D3DPRIMITIVETYPE t, UINT start, UINT count) {
    return Emit(p,8,t,start,count);
}
static HRESULT STDMETHODCALLTYPE TraceDrawIndexedPrimitive(IDirect3DDevice9* p, D3DPRIMITIVETYPE t, INT base, UINT minVertex,
                                  UINT nverts, UINT start, UINT count) {
    return Emit(p,9,t,base,minVertex,nverts,start,count);
}
static void STDMETHODCALLTYPE TraceOMSetRenderTargets(ID3D10Device* p, UINT n, ID3D10RenderTargetView* const* r, ID3D10DepthStencilView* z) {
    Emit(p,20,n,Id(*r),Id(z));
}
static void STDMETHODCALLTYPE TraceClearRenderTargetView(ID3D10Device* p, ID3D10RenderTargetView* r, const float* f) {
    Emit(p,21,Id(r),floats::Bits(f[0]),floats::Bits(f[1]),floats::Bits(f[2]),floats::Bits(f[3]));
}
static void STDMETHODCALLTYPE TraceClearDepthStencilView(ID3D10Device* p, ID3D10DepthStencilView* r, UINT flags, float z, UINT8 mask) {
    Emit(p,22,Id(r),flags,floats::Bits(z),mask);
}
static void STDMETHODCALLTYPE TraceIASetInputLayout(ID3D10Device* p, ID3D10InputLayout* layout) {
    Emit(p,23,Id(layout));
}
static void STDMETHODCALLTYPE TraceIASetVertexBuffers(ID3D10Device* p, UINT slot, UINT n, ID3D10Buffer* const* b, const UINT* s, const UINT* o) {
    Emit(p,24,slot,n,Id(*b),*s,*o);
}
static void STDMETHODCALLTYPE TraceIASetIndexBuffer(ID3D10Device* p, ID3D10Buffer* b, DXGI_FORMAT f, UINT o) {
    Emit(p,25,Id(b),f,o);
}
static void STDMETHODCALLTYPE TraceIASetPrimitiveTopology(ID3D10Device* p, D3D10_PRIMITIVE_TOPOLOGY t) { Emit(p,26,t); }
static void STDMETHODCALLTYPE TraceDraw(ID3D10Device* p, UINT n, UINT start) { Emit(p,27,n,start); }
static void STDMETHODCALLTYPE TraceDrawIndexed(ID3D10Device* p, UINT n, UINT start, INT base) { Emit(p,28,n,start,base); }
static void STDMETHODCALLTYPE TraceDrawInstanced(ID3D10Device* p, UINT n, UINT count, UINT start, UINT first) {
    Emit(p,29,n,count,start,first);
}
static void STDMETHODCALLTYPE TraceDrawIndexedInstanced(ID3D10Device* p, UINT n, UINT count, UINT start, INT base, UINT first) {
    Emit(p,30,n,count,start,base,first);
}
static void SetupDevices() {
    vt9.SetRenderTarget = TraceSetRenderTarget;
    vt9.SetDepthStencilSurface = TraceSetDepthStencilSurface;
    vt9.Clear = TraceClear;
    vt9.SetVertexDeclaration = TraceSetVertexDeclaration;
    vt9.SetStreamSource = TraceSetStreamSource;
    vt9.SetStreamSourceFreq = TraceSetStreamSourceFreq;
    vt9.SetIndices = TraceSetIndices;
    vt9.DrawPrimitive = TraceDrawPrimitive;
    vt9.DrawIndexedPrimitive = TraceDrawIndexedPrimitive;
    vt10.OMSetRenderTargets = TraceOMSetRenderTargets;
    vt10.ClearRenderTargetView = TraceClearRenderTargetView;
    vt10.ClearDepthStencilView = TraceClearDepthStencilView;
    vt10.IASetInputLayout = TraceIASetInputLayout;
    vt10.IASetVertexBuffers = TraceIASetVertexBuffers;
    vt10.IASetIndexBuffer = TraceIASetIndexBuffer;
    vt10.IASetPrimitiveTopology = TraceIASetPrimitiveTopology;
    vt10.Draw = TraceDraw;
    vt10.DrawIndexed = TraceDrawIndexed;
    vt10.DrawInstanced = TraceDrawInstanced;
    vt10.DrawIndexedInstanced = TraceDrawIndexedInstanced;
}

struct Case {
    U first, second, cube, depth, face; // 0 = no resource, 1 = resource holding a null view
    U flags, argb, mask, stream, stride, frequency, start, type, format;
    float z;
};
static U View(U id) { return id > 1 ? id : 0; }
