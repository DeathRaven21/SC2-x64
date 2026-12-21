#pragma once
#include "TextureFactory.h"
#include "ImageExport.h"
#include <d3d10effect.h>

namespace gpg::gal {

struct ImageTransfer9 {
    IDirect3DDevice9* device;
    decltype(&D3DXLoadSurfaceFromSurface) load = D3DXLoadSurfaceFromSurface;
    decltype(&D3DXFilterTexture) filter = D3DXFilterTexture;
    void Texture(IDirect3DTexture9* src, IDirect3DTexture9* dst,const RECT* from,const RECT* to) const;
    void Stretch(IDirect3DSurface9* src, IDirect3DSurface9* dst,const RECT* from,const RECT* to,bool linear) const;
    void Readback(IDirect3DSurface9* src,IDirect3DTexture9* dst) const;
    void Update(IDirect3DTexture9* src,IDirect3DTexture9* dst) const;
};

struct TextureView10 {
    const TextureContext& context;
    ID3D10Texture2D* texture;
};
struct TargetView10 {
    const RenderTargetContext& context;
    ID3D10Texture2D* texture;
    ID3D10RenderTargetView* target;
    ID3D10ShaderResourceView* shader;
};
struct Blit10 {
    ID3D10Effect* effect;
    ID3D10EffectTechnique* technique;
    ID3D10Buffer* vertices;
    ID3D10InputLayout* layout;
};
struct ImageTransfer10 {
    ID3D10Device* device;
    DecodeTexture10 decode;
    ImageExport10 encode;
    Blit10 blit;

    void Texture(TextureView10 src,TextureView10 dst,const RECT* from,const RECT* to) const;
    void Stretch(TargetView10 src,TargetView10 dst,const RECT* from,const RECT* to,bool linear) const;
    void Readback(ID3D10Texture2D* src,ID3D10Texture2D* dst) const;
    void Update(ID3D10Texture2D*,ID3D10Texture2D*) const {} // 0xbb19e0
    void DrawBlit(ID3D10RenderTargetView* dst,UINT w,UINT h,ID3D10ShaderResourceView* src) const;
};

} // namespace gpg::gal
