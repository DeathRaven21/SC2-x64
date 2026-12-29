#include "gpg/DeviceD3D9.h"
#include "gpg/BuffersD3D.h"
#include "gpg/DisplayD3D9.h"
#include "gpg/Texture.h"
#include "gpg/GraphicsQuery.h"

namespace gpg::gal {

IDirect3D9* WINAPI DeviceCalls9::CreateExtended(UINT sdk) {
    IDirect3D9Ex* api=nullptr;
    return SUCCEEDED(Direct3DCreate9Ex(sdk,&api)) ? api : nullptr;
}

// Techniques survive a reset. Resolve the current manager on each callback.
struct DeviceD3D9::Hooks final : EffectDeviceHooks {
    DeviceD3D9& owner;
    explicit Hooks(DeviceD3D9& d) : owner(d) {}
    void BeforeTechnique() override {
        if (owner.pipeline_) owner.pipeline_->BeforeTechnique();
    }
    void AfterTechnique() override {
        if (owner.pipeline_) owner.pipeline_->AfterTechnique();
    }
    void BeforeTexture() override {} // 0xb9bc70
    ID3DXEffectStateManager* StateManager9() override {
        return owner.pipeline_ ? owner.pipeline_->StateManager() : nullptr;
    }
};

DeviceD3D9::DeviceD3D9(DeviceCalls9 calls)
    : calls_(calls), hooks_(std::make_shared<Hooks>(*this)) {} // 0xb9b410
DeviceD3D9::~DeviceD3D9() { Shutdown(); } // 0xb9b500, 0xb9b560

void DeviceD3D9::StartPipeline() {
    pipeline_ = std::make_shared<PipelineStateD3D9>(device_); // 0xba1f70
    pipeline_->Defaults();
}

void DeviceD3D9::Initialize(const DeviceContext& requested) { // 0xb9b690
    Shutdown();
    messages_.clear();
    threadId_ = calls_.thread();
    api_ = calls_.create(D3D_SDK_VERSION);
    auto fail = [this] {
        messages_.emplace_back("<LOC GAL0000>Unable to create Direct3D.");
        Shutdown();
    };
    if (!api_) return fail();
    EnumerateAdapters9(api_,adapters_,messages_);
    ValidateHeads9(requested,adapters_,messages_);
    if (requested.heads.empty()) return fail();

    auto focus = static_cast<HWND>(requested.heads[0].focusWindow);
    parameters_ = PresentParameters(requested);
    DWORD flags = D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE;
    if (requested.HeadCount()>1) flags |= D3DCREATE_ADAPTERGROUP_DEVICE;
    unsigned adapter = requested.adapter;
    D3DDEVTYPE type = D3DDEVTYPE_HAL;
    for (unsigned i=0; i<adapters_.size(); ++i) {
        if (adapters_[i].description.find("NVPerfHUD") != std::string::npos) {
            type = D3DDEVTYPE_REF;
            adapter = i;
            messages_.emplace_back("<LOC GAL0004>Enabled use of NVPerfHUD.");
            break;
        }
    }
    if (FAILED(api_->CreateDevice(adapter,type,focus,flags,parameters_.data(),&device_))) {
        // 0xb9b875 retries on the requested adapter even after a PerfHUD override.
        if (requested.adapter>=adapters_.size()) return fail();
        const auto& a = adapters_[requested.adapter];
        if (a.vendorId!=0x8086 ||
            (a.deviceId!=0x2982 && a.deviceId!=0x29a2 && a.deviceId!=0x2a02)) return fail();
        flags = D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED;
        if (FAILED(api_->CreateDevice(requested.adapter,D3DDEVTYPE_HAL,focus,flags,
                                      parameters_.data(),&device_))) return fail();
    }

    resources_ = std::make_shared<DeviceResources9>(calls_.create==DeviceCalls9::CreateExtended);
    draw_ = DrawCommands9(device_);
    StartPipeline();
    context_ = QueryDeviceCaps9(api_,device_,adapters_,requested,messages_,calls_.profiles);
    context_.adapter = adapter;
    outputs_.Initialize(device_,context_.HeadCount(),draw_);
    for (const auto& h : context_.heads) {
        if (!h.SupportsTexture12()) {
            messages_.emplace_back("<LOC GAL0008>Compressed texture support is missing or disabled.");
            break;
        }
    }
    device_->CreateQuery(D3DQUERYTYPE_EVENT,&query_);
    messages_.emplace_back("<LOC GAL0009>Direct3D created.");
    formats_.Initialize(device_);
}

void DeviceD3D9::ReleaseOutputs(bool resetting) {
    output_ = {};
    if (pipeline_) pipeline_->ClearTextures();
    // Reset drops the pipeline before unbinding streams. Shutdown retains it
    // until the head surfaces have been destroyed.
    if (resetting) pipeline_.reset();
    if (device_) {
        draw_.UnsetIndexBuffer();
        for (unsigned stream=0; stream<3; ++stream) draw_.UnsetVertexBuffer(stream);
    }
    if (resources_) resources_->Drain();
    outputs_.Reset();
    if (!resetting) pipeline_.reset();
    if (query_) query_->Release();
    query_ = nullptr;
}

void DeviceD3D9::Shutdown() { // 0xb9b9d0
    ReleaseOutputs(false);
    resources_.reset();
    draw_ = DrawCommands9(nullptr);
    if (device_) device_->Release();
    device_ = nullptr;
    if (api_) api_->Release();
    api_ = nullptr;
    context_ = DeviceContext{};
    // The original left a dangling array pointer after a failed Initialize.
    std::vector<D3DPRESENT_PARAMETERS>().swap(parameters_);
}

void DeviceD3D9::Reset(const DeviceContext& requested) { // 0xb9cfc0
    if (!device_ || requested.heads.empty()) return;
    ReleaseOutputs(true);
    parameters_ = PresentParameters(requested);
    // The original proceeds through capability and output creation even if
    // Reset reports a lost device.
    device_->Reset(parameters_.data());
    RebuildOutputs(requested);
}

void DeviceD3D9::RebuildOutputs(const DeviceContext& requested) {
    context_ = QueryDeviceCaps9(api_,device_,adapters_,requested,messages_,calls_.profiles);
    outputs_.Initialize(device_,context_.HeadCount(),draw_);
    StartPipeline();
    device_->CreateQuery(D3DQUERYTYPE_EVENT,&query_);
}

// The interactive player can lose focus again while Reset dispatches
// window messages. Do not create surfaces or submit work until it succeeds.
// A retry uses fresh parameters because Reset may overwrite them.
HRESULT DeviceD3D9::TryReset() { return TryReset(context_); }

HRESULT DeviceD3D9::TryReset(const DeviceContext& requested) {
    if (!device_ || requested.heads.empty() || calls_.thread()!=threadId_) return D3DERR_INVALIDCALL;
    if (pipeline_) ReleaseOutputs(true);
    // Keep the last working context until D3D accepts this transition.
    // A lost device may need several attempts or the old mode back.
    parameters_=PresentParameters(requested);
    auto hr=device_->Reset(parameters_.data());
    if (FAILED(hr)) return hr;
    RebuildOutputs(requested);
    auto& head=outputs_.Get(0);
    if (!query_ || !head.colors[0] || !head.depth) return E_FAIL;
    auto surfaces=ResolveSurfaces9(head);
    if (!surfaces.first.value_or(nullptr) || !surfaces.depth.value_or(nullptr)) return E_FAIL;
    SetOutput(head);
    return S_OK;
}

void DeviceD3D9::GetDisplayModes(unsigned i,std::vector<DisplayMode>& out) const {
    GetDisplayModes9(adapters_,i,out);
}
void DeviceD3D9::SetOutput(const OutputContext& c) { // 0xb9d3f0
    Device::SetOutput(c);
    draw_.Bind(ResolveSurfaces9(output_));
}
DeviceStatus DeviceD3D9::Test() {
    return device_ ? resources_->Test(device_) : DeviceStatus::Lost;
}

std::shared_ptr<Effect> DeviceD3D9::CreateEffect(const EffectContext& c) {
    return CreateEffect9(device_,hooks_->StateManager9(),c,calls_.effects,hooks_);
}
std::shared_ptr<Texture> DeviceD3D9::CreateTexture(const TextureContext& c) {
    return CreateTexture9(resources_,device_,c,calls_.textures);
}
std::shared_ptr<RenderTarget> DeviceD3D9::CreateRenderTarget(const RenderTargetContext& c) {
    return CreateRenderTarget9(device_,c);
}
std::shared_ptr<CubeRenderTarget> DeviceD3D9::CreateCubeRenderTarget(const CubeRenderTargetContext& c) {
    return CreateCubeRenderTarget9(device_,c);
}
std::shared_ptr<DepthStencilTarget> DeviceD3D9::CreateDepthStencilTarget(const DepthStencilTargetContext& c) {
    return CreateDepthStencilTarget9(device_,c);
}
std::shared_ptr<VertexFormat> DeviceD3D9::GetVertexFormat(unsigned type) {
    return formats_.GetVertexFormat(type);
}
std::shared_ptr<VertexBuffer> DeviceD3D9::CreateVertexBuffer(const VertexBufferContext& c) {
    return std::make_shared<VertexBufferD3D9>(resources_,device_,c);
}
std::shared_ptr<IndexBuffer> DeviceD3D9::CreateIndexBuffer(const IndexBufferContext& c) {
    return std::make_shared<IndexBufferD3D9>(resources_,device_,c);
}
std::shared_ptr<Query> DeviceD3D9::CreateQuery(const QueryContext& c) {
    return CreateQuery9(device_,c);
}

bool DeviceD3D9::SetLayout(std::shared_ptr<VertexFormat> format) {
    auto* f = dynamic_cast<VertexFormatD3D9*>(format.get());
    return f && draw_.SetLayout(f->Native());
}
void DeviceD3D9::SetVertexBuffer(uint32_t stream, std::shared_ptr<VertexBuffer> buffer,
                                   uint32_t frequency, uint32_t start) {
    auto* v = dynamic_cast<VertexBufferD3D9*>(buffer.get());
    if (v) draw_.SetVertexBuffer(stream,v->Native(),v->GetContext(),frequency,start);
}
void DeviceD3D9::SetIndexBuffer(std::shared_ptr<IndexBuffer> buffer) {
    auto* i = dynamic_cast<IndexBufferD3D9*>(buffer.get());
    if (i) draw_.SetIndexBuffer(i->Native());
}
void DeviceD3D9::SetCursor(const CursorContext& c) {
    auto* t = dynamic_cast<TextureAccess9*>(c.texture.get());
    Frame().SetCursor(c.hotspot,t ? t->SurfaceTexture() : nullptr);
}

void DeviceD3D9::Readback(const std::shared_ptr<RenderTarget>& src, const std::shared_ptr<Texture>& dst) {
    auto* a = dynamic_cast<RenderTargetD3D9*>(src.get());
    auto* b = dynamic_cast<TextureAccess9*>(dst.get());
    if (a && b) Transfer().Readback(a->Surface(), b->SurfaceTexture());
}
void DeviceD3D9::Stretch(const std::shared_ptr<RenderTarget>& src, const std::shared_ptr<RenderTarget>& dst,
                         const RECT* from, const RECT* to, bool linear) {
    auto* a = dynamic_cast<RenderTargetD3D9*>(src.get());
    auto* b = dynamic_cast<RenderTargetD3D9*>(dst.get());
    if (a && b) Transfer().Stretch(a->Surface(), b->Surface(), from, to, linear);
}
void DeviceD3D9::CopyTexture(const std::shared_ptr<Texture>& src, const std::shared_ptr<Texture>& dst,
                             const RECT* from, const RECT* to) {
    auto* a = dynamic_cast<TextureAccess9*>(src.get());
    auto* b = dynamic_cast<TextureAccess9*>(dst.get());
    if (a && b) Transfer().Texture(a->SurfaceTexture(), b->SurfaceTexture(), from, to);
}
void DeviceD3D9::UpdateTexture(const std::shared_ptr<Texture>& src, const std::shared_ptr<Texture>& dst) {
    auto* a = dynamic_cast<TextureAccess9*>(src.get());
    auto* b = dynamic_cast<TextureAccess9*>(dst.get());
    if (a && b) Transfer().Update(a->SurfaceTexture(), b->SurfaceTexture());
}

} // namespace gpg::gal
