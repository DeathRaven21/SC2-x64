#pragma once
#include "GraphicsContext.h"
#include <vector>

struct IDirect3DDevice9;
struct IDirect3DQuery9;
struct IDirect3DTexture9;
struct ID3D10Device;
struct IDXGISwapChain;

namespace gpg::gal {

struct Viewport {
    uint32_t x, y, width, height;
    float minDepth, maxDepth;
};

// All COM interfaces here are borrowed from the corresponding device.
class FrameCommands9 {
    IDirect3DDevice9* device_;
    IDirect3DQuery9* query_;
public:
    FrameCommands9(IDirect3DDevice9* d, IDirect3DQuery9* q) : device_(d), query_(q) {}
    void BeginScene();
    void EndScene();
    void Present(uint32_t);
    void SetCursor(CursorContext::Point hotspot, IDirect3DTexture9* texture);
    void ApplyCursor() {} // 0xb9d350 hardware cursor is set immediately
    void ShowCursor(bool visible);
    void SetViewport(const Viewport&);
    void GetViewport(Viewport&) const;
};

class FrameCommands10 {
    ID3D10Device* device_;
public:
    explicit FrameCommands10(ID3D10Device* d) : device_(d) {}
    void BeginScene() {} // 0xbb1e90
    void EndScene() {}   // 0xbb1ea0
    void Present(const std::vector<IDXGISwapChain*>&, uint32_t);
    void SetViewport(const Viewport&);
    void GetViewport(Viewport&) const;
};

} // namespace gpg::gal
