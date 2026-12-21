#pragma once
#include "gpg/RenderTargets.h"
#include "gpg/TextureD3D.h"

namespace transfer_probe {
using namespace gpg::gal;

// The transfer suite checks the individual GAL operations against x86.
// Exercise the additional resource unwrapping through each active backend.
inline unsigned calls;
inline RECT from{3,4,5,6}, to{7,8,9,10};
inline IDirect3DSurface9Vtbl surfaceTable{};
inline IDirect3DSurface9 surfaces[2]{{&surfaceTable},{&surfaceTable}};
inline IDirect3DTexture9Vtbl texTable{};
inline IDirect3DTexture9 tex[2]{{&texTable},{&texTable}};
inline HRESULT WINAPI Load(IDirect3DSurface9* b, const PALETTEENTRY*, const RECT* destination,
                           IDirect3DSurface9* a, const PALETTEENTRY*, const RECT* source, DWORD, D3DCOLOR) {
    Check(a == surfaces && b == surfaces + 1 && source == &from && destination == &to);
    ++calls;
    return S_OK;
}
inline HRESULT WINAPI Filter(IDirect3DBaseTexture9* dst, const PALETTEENTRY*, UINT, DWORD) {
    Check(static_cast<void*>(dst) == tex + 1);
    ++calls;
    return S_OK;
}
inline void Validate9(Renderer& renderer, IDirect3DDevice9& device, IDirect3DDevice9Vtbl& table) {
    calls = 0;
    surfaceTable.GetDesc = [](IDirect3DSurface9*, D3DSURFACE_DESC* desc) -> HRESULT { *desc = {}; return S_OK; };
    surfaceTable.Release = [](IDirect3DSurface9*) -> ULONG { return 0; };
    texTable.GetSurfaceLevel = [](IDirect3DTexture9* t, UINT level, IDirect3DSurface9** dst) -> HRESULT {
        Check(!level);
        *dst = &surfaces[t - tex];
        return S_OK;
    };
    table.StretchRect = [](IDirect3DDevice9*, IDirect3DSurface9* a, const RECT* source,
                           IDirect3DSurface9* b, const RECT* destination, D3DTEXTUREFILTERTYPE f) -> HRESULT {
        Check(a == surfaces && b == surfaces + 1 && source == &from && destination == &to && f == D3DTEXF_LINEAR);
        ++calls;
        return S_OK;
    };
    table.GetRenderTargetData = [](IDirect3DDevice9*, IDirect3DSurface9* a, IDirect3DSurface9* b) -> HRESULT {
        Check(a == surfaces && b == surfaces + 1);
        ++calls;
        return S_OK;
    };
    table.UpdateTexture = [](IDirect3DDevice9*, IDirect3DBaseTexture9* a, IDirect3DBaseTexture9* b) -> HRESULT {
        Check(static_cast<void*>(a) == tex && static_cast<void*>(b) == tex + 1);
        ++calls;
        return S_OK;
    };
    TextureContext c;
    c.type = 1;
    auto a = std::make_shared<TextureAccess9>(c,&device,tex);
    auto b = std::make_shared<TextureAccess9>(c,&device,tex+1);
    auto src = std::make_shared<RenderTargetD3D9>(&device,surfaces);
    auto dst = std::make_shared<RenderTargetD3D9>(&device,surfaces+1);
    renderer.Readback(src,b);
    renderer.Stretch(src,dst,&from,&to,true);
    renderer.CopyTexture(a,b,&from,&to);
    renderer.UpdateTexture(a,b);
    Check(calls == 5);
}

inline ID3D10Texture2DVtbl imageTable{};
inline ID3D10Texture2D images[2]{{&imageTable},{&imageTable}};
inline void Validate10(Renderer& renderer, ID3D10Device& device, ID3D10DeviceVtbl& table) {
    calls = 0;
    imageTable.GetDesc = [](ID3D10Texture2D*, D3D10_TEXTURE2D_DESC* desc) { *desc = {}; };
    imageTable.Release = [](ID3D10Texture2D*) -> ULONG { return 0; };
    table.CopyResource = [](ID3D10Device*, ID3D10Resource* b, ID3D10Resource* a) {
        Check(static_cast<void*>(a) == images && static_cast<void*>(b) == images + 1);
        ++calls;
    };
    table.CopySubresourceRegion = [](ID3D10Device*, ID3D10Resource* b, UINT, UINT x, UINT y, UINT,
                                     ID3D10Resource* a, UINT, const D3D10_BOX* box) {
        Check(static_cast<void*>(a) == images && static_cast<void*>(b) == images + 1);
        Check(x == 7 && y == 8 && box && box->left == 3 && box->top == 4);
        ++calls;
    };
    auto a = std::make_shared<TextureD3D10>(&device,TextureContext{},images,nullptr);
    auto b = std::make_shared<TextureD3D10>(&device,TextureContext{},images+1,nullptr);
    auto src = std::make_shared<RenderTargetD3D10>(RenderTargetContext{},images,nullptr,nullptr);
    auto dst = std::make_shared<RenderTargetD3D10>(RenderTargetContext{},images+1,nullptr,nullptr);
    renderer.Readback(src,b);
    renderer.Stretch(src,dst,&from,&to,false);
    renderer.CopyTexture(a,b,&from,&to);
    renderer.UpdateTexture(a,b);
    Check(calls == 3);
}

} // namespace transfer_probe
