#include "gpg/DeviceD3D10.h"
#include "gpg/BuffersD3D.h"
#include "gpg/GraphicsQuery.h"

namespace gpg::gal {

struct DeviceD3D10::Hooks final : EffectDeviceHooks {
    std::weak_ptr<PipelineStateD3D10> pipeline;
    explicit Hooks(const std::shared_ptr<PipelineStateD3D10>& p) : pipeline(p) {}
    void BeforeTechnique() override { if (auto p=pipeline.lock()) p->BeforeTechnique(); }
    void AfterTechnique() override { if (auto p=pipeline.lock()) p->AfterTechnique(); }
    void BeforeTexture() override {} // 0xbb05b0
    ID3DXEffectStateManager* StateManager9() override { return nullptr; }
};

DeviceD3D10::DeviceD3D10(DeviceCalls10 calls)
    : runtime_(calls.modules), cursor_(calls.cursor) {} // 0xbafda0
DeviceD3D10::~DeviceD3D10() { Shutdown(); } // 0xbaff40

// 0xbb0090. The first enumerated adapter supplies the device regardless
// of the requested primary index. Retain one swap-chain position per head.
bool DeviceD3D10::Start(const DeviceContext& c) {
    if (!runtime_.Load()) return false;
    messages_.clear();
    if (FAILED(runtime_.CreateFactory(&factory_)) || !factory_) return false;
    EnumerateAdapters10(factory_,adapters_);
    if (adapters_.empty()) return false;
    if (FAILED(runtime_.CreateDevice(adapters_.front().adapter,&device_)) || !device_) return false;
    CreateSwapChains10(factory_,device_,c,chains_);
    if (!effects_.Initialize(device_,runtime_.effects)) return false;
    draw_=DrawCommands10(device_);
    pipeline_=std::make_shared<PipelineStateD3D10>(device_);
    pipeline_->Defaults();
    hooks_=std::make_shared<Hooks>(pipeline_);
    context_=QueryDeviceCaps10(device_,adapters_,c);
    outputs_.Initialize(device_,chains_,output_);
    return true;
}
void DeviceD3D10::Initialize(const DeviceContext& c) {
    if (device_ || factory_) Shutdown();
    if (!Start(c)) Shutdown();
}

// 0xbb02c0. Release the array before the swap chains. The active output
// has its own references and survives until reassignment or destruction.
void DeviceD3D10::Shutdown() {
    outputs_.Reset();
    for (auto* chain:chains_) if (chain) chain->Release();
    chains_.clear();
    for (auto& adapter:adapters_) adapter.Reset();
    adapters_.clear();
    hooks_.reset();
    pipeline_.reset();
    if (factory_) factory_->Release();
    factory_=nullptr;
    if (device_) device_->Release();
    device_=nullptr;
    effects_.Reset();
    cursor_.Reset();
    draw_=DrawCommands10(nullptr);
    context_=DeviceContext{};
    runtime_.Reset();
}

void DeviceD3D10::SetOutput(const OutputContext& c) { // 0xbb2010
    Device::SetOutput(c);
    draw_.Bind(ResolveViews10(c));
}
void DeviceD3D10::Clear(bool color,bool depth,bool stencil,uint32_t argb,float z,uint32_t mask) {
    draw_.Clear(ResolveViews10(output_),color,depth,stencil,argb,z,mask);
}

std::shared_ptr<Effect> DeviceD3D10::CreateEffect(const EffectContext& c) {
    return CreateEffect10(device_,c,runtime_.effects,hooks_);
}
std::shared_ptr<Texture> DeviceD3D10::CreateTexture(const TextureContext& c) {
    return CreateTexture10(device_,c,runtime_.decode);
}
std::shared_ptr<RenderTarget> DeviceD3D10::CreateRenderTarget(const RenderTargetContext& c) {
    return CreateRenderTarget10(device_,c);
}
std::shared_ptr<CubeRenderTarget> DeviceD3D10::CreateCubeRenderTarget(const CubeRenderTargetContext& c) {
    return CreateCubeRenderTarget10(c);
}
std::shared_ptr<DepthStencilTarget> DeviceD3D10::CreateDepthStencilTarget(const DepthStencilTargetContext& c) {
    return CreateDepthStencilTarget10(device_,c);
}
std::shared_ptr<VertexFormat> DeviceD3D10::GetVertexFormat(unsigned type) {
    return GetVertexFormat10(device_,effects_.Layouts(),type);
}
std::shared_ptr<VertexBuffer> DeviceD3D10::CreateVertexBuffer(const VertexBufferContext& c) {
    return std::make_shared<VertexBufferD3D10>(device_,c);
}
std::shared_ptr<IndexBuffer> DeviceD3D10::CreateIndexBuffer(const IndexBufferContext& c) {
    return std::make_shared<IndexBufferD3D10>(device_,c);
}
std::shared_ptr<Query> DeviceD3D10::CreateQuery(const QueryContext& c) { return CreateQuery10(c); }

bool DeviceD3D10::SetLayout(std::shared_ptr<VertexFormat> format) {
    auto* f = dynamic_cast<VertexFormatD3D10*>(format.get());
    return f && draw_.SetLayout(f->Native());
}
void DeviceD3D10::SetVertexBuffer(uint32_t stream, std::shared_ptr<VertexBuffer> buffer,
                                   uint32_t frequency, uint32_t start) {
    auto* v = dynamic_cast<VertexBufferD3D10*>(buffer.get());
    if (v) draw_.SetVertexBuffer(stream,v->Native(),v->GetContext(),frequency,start);
}
void DeviceD3D10::SetIndexBuffer(std::shared_ptr<IndexBuffer> buffer) {
    auto* i = dynamic_cast<IndexBufferD3D10*>(buffer.get());
    if (i) draw_.SetIndexBuffer(i->Native(),i->GetContext());
}

void DeviceD3D10::Readback(const std::shared_ptr<RenderTarget>& src, const std::shared_ptr<Texture>& dst) {
    auto* a = dynamic_cast<RenderTargetD3D10*>(src.get());
    auto* b = dynamic_cast<TextureD3D10*>(dst.get());
    if (a && b) Transfer().Readback(a->Native(), b->Native());
}
void DeviceD3D10::Stretch(const std::shared_ptr<RenderTarget>& src, const std::shared_ptr<RenderTarget>& dst,
                          const RECT* from, const RECT* to, bool linear) {
    auto* a = dynamic_cast<RenderTargetD3D10*>(src.get());
    auto* b = dynamic_cast<RenderTargetD3D10*>(dst.get());
    if (a && b)
        Transfer().Stretch({a->GetContext(), a->Native(), a->Target(), a->View()},
                           {b->GetContext(), b->Native(), b->Target(), b->View()}, from, to, linear);
}
void DeviceD3D10::CopyTexture(const std::shared_ptr<Texture>& src, const std::shared_ptr<Texture>& dst,
                              const RECT* from, const RECT* to) {
    auto* a = dynamic_cast<TextureD3D10*>(src.get());
    auto* b = dynamic_cast<TextureD3D10*>(dst.get());
    if (a && b) Transfer().Texture({a->GetContext(), a->Native()}, {b->GetContext(), b->Native()}, from, to);
}
void DeviceD3D10::UpdateTexture(const std::shared_ptr<Texture>&, const std::shared_ptr<Texture>&) {
    // 0xbb19e0 returns immediately, even for null resources.
}

} // namespace gpg::gal
