#include "gpg/FrameCommands.h"
#include <cstring>
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>

namespace gpg::gal {

void FrameCommands9::BeginScene() { // 0xb9d210
    device_->BeginScene();
    query_->Issue(D3DISSUE_END);
}
void FrameCommands9::EndScene() { // 0xb9d240
    device_->EndScene();
    device_->SetStreamSource(0,nullptr,0,0);
}
void FrameCommands9::Present(uint32_t) { // 0xb9d280
    while (query_->GetData(nullptr,0,D3DGETDATA_FLUSH) == S_FALSE) {}
    device_->Present(nullptr,nullptr,nullptr,nullptr);
}
void FrameCommands9::SetCursor(CursorContext::Point hotspot, IDirect3DTexture9* texture) { // 0xb9d2d0
    if (!texture) return;
    IDirect3DSurface9* surface = nullptr;
    texture->GetSurfaceLevel(0,&surface);
    device_->SetCursorProperties(hotspot.x,hotspot.y,surface);
    if (surface) surface->Release();
}
void FrameCommands9::ShowCursor(bool visible) { // 0xb9d360
    device_->ShowCursor(visible);
}
void FrameCommands9::SetViewport(const Viewport& v) { // 0xb9d390
    D3DVIEWPORT9 viewport{v.x,v.y,v.width,v.height,v.minDepth,v.maxDepth};
    device_->SetViewport(&viewport);
}
void FrameCommands9::GetViewport(Viewport& v) const { // 0xb9d3c0
    // The caller's storage is the output buffer in the original. Preserve it
    // when the driver fails without writing the result.
    D3DVIEWPORT9 viewport;
    static_assert(sizeof viewport == sizeof v);
    std::memcpy(&viewport,&v,sizeof v);
    device_->GetViewport(&viewport);
    std::memcpy(&v,&viewport,sizeof v);
}

void FrameCommands10::Present(const std::vector<IDXGISwapChain*>& chains, uint32_t) { // 0xbb1eb0
    for (auto* chain : chains) if (chain) chain->Present(0,0);
}
void FrameCommands10::SetViewport(const Viewport& v) { // 0xbb1f40
    D3D10_VIEWPORT viewport{int(v.x),int(v.y),v.width,v.height,v.minDepth,v.maxDepth};
    device_->RSSetViewports(1,&viewport);
}
void FrameCommands10::GetViewport(Viewport& v) const { // 0xbb1fa0
    UINT count = 1;
    D3D10_VIEWPORT viewport{};
    device_->RSGetViewports(&count,&viewport);
    v = {uint32_t(viewport.TopLeftX),uint32_t(viewport.TopLeftY),
         viewport.Width,viewport.Height,viewport.MinDepth,viewport.MaxDepth};
}

} // namespace gpg::gal
