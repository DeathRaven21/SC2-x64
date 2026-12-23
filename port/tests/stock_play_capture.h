#pragma once
#include "stock_play_window.h"
#include "../src/moho/FrameDumpConsole.h"
#include <filesystem>

namespace stockplay {
// Keep interactive captures next to the local save slots. Install the
// path before input is enabled, including in direct and replay sessions.
inline void BindScreenshots() {
    Moho::draw::FrameDumpConsole::Get().SetScreenshots([](lua_State*) {
        std::error_code error;
        std::filesystem::create_directory("screenshots",error);
        if (error) std::fputs("Could not create local screenshots folder.\n",stderr);
        return std::string("screenshots");
    });
}

// Decode the actual bitmap in the hidden check. The separate PNG diagnostic
// comes from the displayed surface and is never used to produce this file.
inline void CheckBitmap(Window& host,const std::string& path,const terrainframe::Snapshot& expected) {
    auto file=std::filesystem::u8path(path);
    Require(file.parent_path()=="screenshots" && file.extension()==".bmp","Local screenshot name");
    D3DXIMAGE_INFO info{};
    Require(SUCCEEDED(D3DXGetImageInfoFromFileW(file.c_str(),&info)) && info.ImageFileFormat==D3DXIFF_BMP &&
            info.Width==width && info.Height==height && expected.size()==width*height,"Screenshot bitmap");
    IDirect3DSurface9* image=nullptr;
    Require(SUCCEEDED(host.renderer.Native()->CreateOffscreenPlainSurface(
                width,height,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&image,nullptr)) && image,"Screenshot surface");
    std::shared_ptr<IDirect3DSurface9> keep(image,[](auto* p) { p->Release(); });
    Require(SUCCEEDED(D3DXLoadSurfaceFromFileW(image,nullptr,nullptr,file.c_str(),nullptr,D3DX_FILTER_NONE,
                                              0,nullptr)),"Load screenshot");
    D3DLOCKED_RECT pixels{};
    Require(SUCCEEDED(image->LockRect(&pixels,nullptr,D3DLOCK_READONLY)),"Read screenshot");
    unsigned different=0;
    for (unsigned y=0;y<height;++y) {
        auto* row=reinterpret_cast<const uint32_t*>(static_cast<const char*>(pixels.pBits)+y*pixels.Pitch);
        for (unsigned x=0;x<width;++x) different+=unsigned((row[x]&0xffffffu)!=expected[y*width+x]);
    }
    image->UnlockRect();
    std::printf("HUD Ctrl-F screenshot %s pixels %zu differences %u\n",path.c_str(),expected.size(),different);
    Require(!different,"Screenshot differs from visible frame");
}
} // namespace stockplay
