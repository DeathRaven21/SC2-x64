#pragma once
#include "Renderer.h"
#include "DeviceCaps9.h"
#include "DisplayOutputs.h"
#include "EffectFactory.h"
#include "FrameCommands.h"
#include "ImageTransfer.h"
#include "PipelineState.h"
#include "VertexFormat.h"

namespace gpg::gal {

struct DeviceCalls9 {
    // Optional native backend for hosts that expose hardware only via 9Ex.
    static IDirect3D9* WINAPI CreateExtended(UINT sdk);
    decltype(&Direct3DCreate9) create = Direct3DCreate9;
    decltype(&GetCurrentThreadId) thread = GetCurrentThreadId;
    ProfileCalls9 profiles;
    TextureCalls9 textures;
    EffectCalls9 effects;
    ImageExport9 images;
    decltype(&D3DXLoadSurfaceFromSurface) load = D3DXLoadSurfaceFromSurface;
    decltype(&D3DXFilterTexture) filter = D3DXFilterTexture;
};

class DeviceD3D9 final : public Renderer {
    struct Hooks;
    DeviceCalls9 calls_;
    uint32_t threadId_ = 0;
    Diagnostics messages_;
    Adapters9 adapters_;
    DeviceContext context_;
    std::shared_ptr<DeviceResources9> resources_;
    std::shared_ptr<PipelineStateD3D9> pipeline_;
    std::shared_ptr<EffectDeviceHooks> hooks_;
    IDirect3D9* api_ = nullptr;
    IDirect3DDevice9* device_ = nullptr;
    DisplayOutputs outputs_;
    IDirect3DQuery9* query_ = nullptr;
    DrawCommands9 draw_{nullptr};
    VertexFormats9 formats_;
    std::vector<D3DPRESENT_PARAMETERS> parameters_;

    void StartPipeline();
    void ReleaseOutputs(bool resetting);
    void RebuildOutputs(const DeviceContext&);
public:
    explicit DeviceD3D9(DeviceCalls9 calls = {});
    ~DeviceD3D9() override;
    void Initialize(const DeviceContext&);
    void Reset(const DeviceContext&) override;
    HRESULT TryReset();
    HRESULT TryReset(const DeviceContext&);
    void Reset() override { Reset(context_); }                                       // 0xb9d190
    void Shutdown();
    IDirect3DDevice9* Native() const { return device_; }
    const Diagnostics& GetDiagnostics() const override { return messages_; }          // 0xb9bc40
    const DeviceContext& GetContext() const override { return context_; }    // 0xb9bc50
    uint32_t GetThreadId() const override { return threadId_; }                       // 0xb9bc60
    void GetDisplayModes(unsigned, std::vector<DisplayMode>&) const override;
    const OutputContext& GetHeadOutput(unsigned i) const override { return outputs_.Get(i); }
    OutputContext& GetHeadOutput(unsigned i) override { return outputs_.Get(i); }
    void SetOutput(const OutputContext&) override;
    std::shared_ptr<PipelineState> GetPipelineState() const override { return pipeline_; } // 0xb9bd60
    DeviceStatus Test() override;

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
    void SetCursor(const CursorContext&) override;
    void ApplyCursor() override { Frame().ApplyCursor(); }
    void ShowCursor(bool visible) override { Frame().ShowCursor(visible); }
    void Present(uint32_t flags) override { Frame().Present(flags); }
    void Clear(bool color, bool depth, bool stencil, uint32_t argb, float z, uint32_t mask) override {
        draw_.Clear(color, depth, stencil, argb, z, mask);
    }

    DrawCommands9& Draw() { return draw_; }
    FrameCommands9 Frame() const { return {device_,query_}; }

    // Resource references stay alive at the caller across each transfer.
    void Readback(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<Texture>&) override;
    void Stretch(const std::shared_ptr<RenderTarget>&, const std::shared_ptr<RenderTarget>&,
                         const RECT* from, const RECT* to, bool linear) override;
    void CopyTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&,
                             const RECT* from, const RECT* to) override;
    void UpdateTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&) override;

    ImageTransfer9 Transfer() const { return {device_,calls_.load,calls_.filter}; }
    const ImageExport9& Export() const { return calls_.images; }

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
