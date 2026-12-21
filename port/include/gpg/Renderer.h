#pragma once
#include "Adapters.h"
#include "DeviceResources.h"
#include "FrameCommands.h"
#include "GraphicsDevice.h"

namespace gpg::gal {

class PipelineState;

// Shared interface for a concrete graphics backend. The narrower Device
// interface also supports resource-only consumers and factory tests.
class Renderer : public Device {
public:
    virtual const Diagnostics& GetDiagnostics() const = 0;
    virtual uint32_t GetThreadId() const = 0;
    virtual void GetDisplayModes(unsigned, std::vector<DisplayMode>&) const = 0;
    virtual const OutputContext& GetHeadOutput(unsigned) const = 0;
    virtual OutputContext& GetHeadOutput(unsigned) = 0;
    virtual std::shared_ptr<PipelineState> GetPipelineState() const = 0;

    // 0xb9cf20, 0xbb1de0. The by-value target is dropped at the return
    // boundary even though both backends return an empty texture.
    std::shared_ptr<Texture> TextureFromTarget(std::shared_ptr<RenderTarget>) { return {}; }
    virtual void Reset() = 0;
    virtual void Reset(const DeviceContext&) = 0;
    virtual DeviceStatus Test() = 0;

    // Both backends return immediately. The names of these slots have not
    // been recovered. Keep the original argument counts and pointer widths.
    void Slot78() {}                                        // 0xb9d1f0, 0xbafd10
    void Slot7c() {}                                        // 0xb9d200, 0xbafd20
    void SlotDC(uintptr_t,uintptr_t) {}                     // 0xb9da20, 0xbafd90

    virtual void BeginScene() = 0;
    virtual void EndScene() = 0;
    virtual void Present(uint32_t flags) = 0;
    virtual void SetCursor(const CursorContext&) = 0;
    virtual void ApplyCursor() = 0;
    virtual void ShowCursor(bool) = 0;
    virtual void SetViewport(const Viewport&) = 0;
    virtual void GetViewport(Viewport&) const = 0;
    virtual void Clear(bool color,bool depth,bool stencil,uint32_t argb,float z,uint32_t mask) = 0;
    virtual bool SetLayout(std::shared_ptr<VertexFormat>) = 0;
    virtual void SetVertexBuffer(uint32_t stream,std::shared_ptr<VertexBuffer>,
                                 uint32_t frequency,uint32_t startVertex) = 0;
    virtual void SetIndexBuffer(std::shared_ptr<IndexBuffer>) = 0;
    virtual void UnsetVertexBuffer(uint32_t stream) = 0;
    virtual void UnsetIndexBuffer() = 0;
    virtual void Draw(const DrawContext&) = 0;
    virtual void DrawIndexed(const DrawIndexedContext&) = 0;

    // Resource references stay alive at the caller across each transfer.
    virtual void Readback(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<Texture>&) = 0;
    virtual void Stretch(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<RenderTarget>&,
                         const RECT* from, const RECT* to, bool linear) = 0;
    virtual void CopyTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&,
                             const RECT* from, const RECT* to) = 0;
    virtual void UpdateTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&) = 0;
    virtual void SlotE8(const DrawIndexedContext&,uintptr_t,uintptr_t,uintptr_t) {} // 0xb9dad0, 0xbb2460
};

} // namespace gpg::gal
