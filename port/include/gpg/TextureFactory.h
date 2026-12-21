#pragma once
#include "TextureD3D.h"
#include <windows.h>
#include <d3dx9.h>
#include <d3d10.h>

namespace gpg::gal {

struct TextureCalls9 {
    decltype(&D3DXCreateTexture) create = D3DXCreateTexture;
    decltype(&D3DXGetImageInfoFromFileInMemory) describe = D3DXGetImageInfoFromFileInMemory;
    decltype(&D3DXCreateTextureFromFileInMemoryEx) load = D3DXCreateTextureFromFileInMemoryEx;
    decltype(&D3DXCreateCubeTextureFromFileInMemoryEx) loadCube = D3DXCreateCubeTextureFromFileInMemoryEx;
    decltype(&D3DXCreateVolumeTextureFromFileInMemoryEx) loadVolume = D3DXCreateVolumeTextureFromFileInMemoryEx;
};

std::shared_ptr<TextureD3D9> CreateTexture9(std::shared_ptr<DeviceResources9>, IDirect3DDevice9*,
                                            const TextureContext&, TextureCalls9 = {});

// The game uses twelve DWORD fields followed by a pointer. Do not use the
// 32-bit size for this structure on a native 64-bit system.
struct ImageOptions10 {
    uint32_t width = ~0u, height = ~0u, depth = ~0u, first = ~0u, levels = 1;
    uint32_t usage = ~0u, bind = ~0u, access = ~0u, misc = ~0u;
    uint32_t format = DXGI_FORMAT_BC3_UNORM, filter = ~0u, mipFilter = ~0u;
    void* sourceInfo = nullptr;
};

// The unversioned d3dx10.dll loader used by SC2 passes six arguments.
using DecodeTexture10 = HRESULT (WINAPI*)(ID3D10Device*,const void*,size_t,void*,void*,ID3D10Resource**);
inline constexpr GUID Texture2DIID{0x9b7e4c04,0x342c,0x4106,{0xa1,0x9f,0x4f,0x27,0x04,0xf6,0x89,0xf0}};
bool ReadDxt5D3D10(ID3D10Device*,DecodeTexture10,const void*,size_t,
                   MemBuffer<char>&,uint32_t& width,uint32_t& height);
std::shared_ptr<TextureD3D10> CreateTexture10(ID3D10Device*,const TextureContext&,DecodeTexture10);

} // namespace gpg::gal
