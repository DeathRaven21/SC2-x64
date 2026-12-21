#pragma once
#include "Renderer.h"
#include "CursorD3D10.h"
#include "DeviceCaps10.h"
#include "DisplayOutputs.h"
#include "FrameCommands.h"
#include "PipelineState.h"
#include "RuntimeD3D10.h"
#include "VertexFormat.h"

namespace gpg::gal {

struct DeviceCalls10 {
    ModuleCalls10 modules;
    CursorCalls cursor;
};

class DeviceD3D10 final : public Renderer {
    struct Hooks;
    RuntimeD3D10 runtime_;
    Diagnostics messages_;
    DeviceContext context_;
    Adapters10 adapters_;
    std::vector<IDXGISwapChain*> chains_;
    std::shared_ptr<PipelineStateD3D10> pipeline_;
    std::shared_ptr<EffectDeviceHooks> hooks_;
    IDXGIFactory* factory_ = nullptr;
    ID3D10Device* device_ = nullptr;
    BuiltinEffects10 effects_;
    DrawCommands10 draw_{nullptr};
    DisplayOutputs outputs_;
    CursorD3D10 cursor_;

    bool Start(const DeviceContext&);
public:
    explicit DeviceD3D10(DeviceCalls10 calls = {});
    ~DeviceD3D10() override;
    void Initialize(const DeviceContext&);
    void Reset(const DeviceContext&) override {}                                       // 0xbb1e60
    void Reset() override {}                                                           // 0xbb1e70
    void Shutdown();
    ID3D10Device* Native() const { return device_; }
    const Diagnostics& GetDiagnostics() const override { return messages_; }           // 0xbb0580
    const DeviceContext& GetContext() const override { return context_; }     // 0xbb0590
    uint32_t GetThreadId() const override { return 0; }                                 // 0xbb05a0, never assigned
    void GetDisplayModes(unsigned i, std::vector<DisplayMode>& out) const override {
        GetDisplayModes10(adapters_,i,out);
    }
    OutputContext& GetHeadOutput(unsigned i) override { return outputs_.Get(i); }
    const OutputContext& GetHeadOutput(unsigned i) const override { return outputs_.Get(i); }
    void SetOutput(const OutputContext&) override;
    std::shared_ptr<PipelineState> GetPipelineState() const override { return pipeline_; } // 0xbb05f0
    DeviceStatus Test() override { return TestDevice10(); }

    void BeginScene() override { Frame().BeginScene(); }
    void EndScene() override { Frame().EndScene(); }
    void SetViewport(const Viewport& v) override { Frame().SetViewport(v); }
    void GetViewport(Viewport& v) const override { Frame().GetViewport(v); }
    bool SetLayout(std::shared_ptr<VertexFormat>) override;
    void SetVertexBuffer(uint32_t stream, std::shared_ptr<VertexBuffer>, uint32_t frequency, uint32_t start) override;
    void SetIndexBuffer(std::shared_ptr<IndexBuffer>) override;
    void UnsetVertexBuffer(uint32_t stream) override { draw_.UnsetVertexBuffer(stream); }
    void UnsetIndexBuffer() override { draw_.UnsetIndexBuffer(); }
    void Draw(const DrawContext& c) override { draw_.Draw(c); }
    void DrawIndexed(const DrawIndexedContext& c) override { draw_.DrawIndexed(c); }
    void SetCursor(const CursorContext& c) override { cursor_.Set(c); }
    void ApplyCursor() override { cursor_.Apply(); }
    void ShowCursor(bool visible) override { cursor_.Show(visible); }

    DrawCommands10& Draw() { return draw_; }
    FrameCommands10 Frame() const { return FrameCommands10(device_); }
    CursorD3D10& Cursor() { return cursor_; }
    void Present(uint32_t flags) override { Frame().Present(chains_,flags); }
    void Clear(bool color, bool depth, bool stencil, uint32_t argb, float z, uint32_t mask) override;

    // Resource references stay alive at the caller across each transfer.
    void Readback(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<Texture>&) override;
    void Stretch(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<RenderTarget>&,
                         const RECT* from, const RECT* to, bool linear) override;
    void CopyTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&,
                             const RECT* from, const RECT* to) override;
    void UpdateTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&) override;

    ImageTransfer10 Transfer() const { return {device_,runtime_.decode,runtime_.images,effects_.Blit()}; }
    const ImageExport10& Export() const { return runtime_.images; }

    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override;
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override;
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override;
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override;
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override;
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned) override;
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext&) override;
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext&) override;
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override;
};

} // namespace gpg::gal
