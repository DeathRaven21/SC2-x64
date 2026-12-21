#pragma once
#include "MemBuffer.h"
#include <windows.h>
#include <d3d10.h>
#include <d3dx9.h>
#include <string>

namespace gpg::gal {

enum class ImageFormat : uint32_t { Bmp, Jpg, Tga, Png, Dds };

struct ImageExport9 {
    decltype(&D3DXCreateBuffer) create = D3DXCreateBuffer;
    decltype(&D3DXSaveSurfaceToFileInMemory) memory = D3DXSaveSurfaceToFileInMemory;
    decltype(&D3DXSaveSurfaceToFileW) writeWide = D3DXSaveSurfaceToFileW;
    decltype(&D3DXSaveSurfaceToFileA) write = D3DXSaveSurfaceToFileA;
    decltype(&D3DXSaveTextureToFileA) save = D3DXSaveTextureToFileA;

    void Texture(IDirect3DTexture9*,const std::string&,ImageFormat,MemBuffer<char>* out) const;
    void Surface(IDirect3DSurface9*,const std::string&,ImageFormat) const;
    void Cube(IDirect3DCubeTexture9*,const std::string&) const;
    void ToDDS(IDirect3DTexture9*,MemBuffer<char>& out) const;
};

struct ImageExport10 {
    HRESULT (WINAPI* create)(size_t,ID3D10Blob**);
    HRESULT (WINAPI* memory)(ID3D10Resource*,uint32_t,ID3D10Blob**);
    HRESULT (WINAPI* write)(ID3D10Resource*,uint32_t,const char*);

    void Texture(ID3D10Texture2D*,const std::string&,ImageFormat,MemBuffer<char>* out) const;
    void Surface(ID3D10Texture2D*,const std::string&,ImageFormat) const;
    void Cube(ID3D10Texture2D*,const std::string&) const {} // 0xbb1b70
    void ToDDS(ID3D10Texture2D*,MemBuffer<char>& out) const;
};

} // namespace gpg::gal
