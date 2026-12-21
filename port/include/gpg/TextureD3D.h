#pragma once
#include "Texture.h"
#include "DeviceResources.h"

struct ID3D10ShaderResourceView;
struct IDirect3DCubeTexture9;
struct IDirect3DVolumeTexture9;

namespace gpg::gal {

// GAL uses 20 for an unrecognized driver format. The reverse lookup takes
// the first matching entry, e.g. DXGI format 28 precedes 30 for GAL 2.
uint32_t TextureFormat9(uint32_t d3d);
uint32_t NativeFormat9(uint32_t gal);
uint32_t TextureFormat10(uint32_t dxgi);
uint32_t NativeFormat10(uint32_t gal);

class TextureD3D9 final : public TextureAccess9 {
    std::shared_ptr<DeviceResources9> resources_;
public:
    TextureD3D9(std::shared_ptr<DeviceResources9>, IDirect3DDevice9*, const TextureContext&,
                IDirect3DBaseTexture9*);
    ~TextureD3D9() override;
    void ToDDS(MemBuffer<char>&) const override;
    void Reset();
    IDirect3DBaseTexture9* Native() const { return texture_; }
    IDirect3DCubeTexture9* CubeTexture() const;
    IDirect3DVolumeTexture9* VolumeTexture() const;
};

class TextureD3D10 final : public TextureAccess10 {
    ID3D10ShaderResourceView* view_ = nullptr;
    uint32_t requestedFormat_ = 0;
public:
    TextureD3D10(ID3D10Device*, const TextureContext&, ID3D10Texture2D*, ID3D10ShaderResourceView*);
    ~TextureD3D10() override;
    void ToDDS(MemBuffer<char>&) const override;
    void Reset();
    ID3D10Texture2D* Native() const { return texture_; }
    ID3D10ShaderResourceView* View() const { return view_; }
    uint32_t RequestedFormat() const { return requestedFormat_; }
};

} // namespace gpg::gal
