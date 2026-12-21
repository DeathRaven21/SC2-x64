#pragma once
#include "../src/moho/D3DDevice.h"
#include "gpg/PipelineState.h"
#include "cd3d_fixture.h"

namespace device_test {
namespace gal = gpg::gal;
using namespace Moho;
static std::shared_ptr<U> resources[10];
template<class T> static std::shared_ptr<T> Ref(U i) {
    return {resources[i], reinterpret_cast<T*>(resources[i].get())};
}
template<class T> static U Id(const std::shared_ptr<T>& p) {
    return p ? *reinterpret_cast<const U*>(p.get()) : 0;
}
struct TextureSheet final : ID3DTextureSheet {
    U id;
    explicit TextureSheet(U i) : id(i) {}
    gpg::Vector3 GetSize() const override { return {float(id),float(id),0}; }
    std::shared_ptr<gal::Texture> GetTexture() const override {
        Trace('t',id);
        return Ref<gal::Texture>(id != 8 ? id : 0);
    }
};
struct ColorSheet final : ID3DRenderTarget {
    U id;
    explicit ColorSheet(U i) : id(i) {}
    std::shared_ptr<gal::RenderTarget> GetTarget() const override {
        Trace('c',id);
        return Ref<gal::RenderTarget>(id);
    }
};
struct DepthSheet final : ID3DDepthStencil {
    U id;
    explicit DepthSheet(U i) : id(i) {}
    std::shared_ptr<gal::DepthStencilTarget> GetDepth() const override {
        Trace('d',id);
        return Ref<gal::DepthStencilTarget>(id);
    }
};
template<class T> struct Geometry final : T {
    U id, size;
    Geometry(U i,U n) : id(i), size(n) {}
    U GetCount() const override { Trace('n',id); return size; }
    void Bind() override { Trace('b',id); }
    void Unbind() override { Trace('u',id); }
};
struct State final : gal::PipelineState {
    void SetColorWrite(bool c, bool a) override { Trace('W',c,a); }
    void Defaults() override { std::abort(); }
    void Invalidate() override { std::abort(); }
    void ClearTextures() override { std::abort(); }
    void ClearTexture(DWORD) override { std::abort(); }
    void SetWireframe(bool) override { std::abort(); }
    void SetFog(bool,const D3DMATRIX*,float,float,D3DCOLOR) override { std::abort(); }
    void SetClipPlane(DWORD,bool,const D3DXVECTOR3*,const D3DXVECTOR3*,const D3DXMATRIX*) override { std::abort(); }
    void BeforeTechnique() override { std::abort(); }
    void AfterTechnique() override { std::abort(); }
};

struct RendererProbe : gal::Renderer {
    gal::DeviceContext c;
    std::shared_ptr<State> state = std::make_shared<State>();
    void Initialize(const gal::DeviceContext& input) { c = input; }
    const gal::DeviceContext& GetContext() const override { return c; }
    U GetThreadId() const override { return ownThread ? GetCurrentThreadId() : 0; }
    void BeginScene() override { Trace('B'); }
    void EndScene() override { Trace('E'); }
    void Clear(bool color,bool depth,bool stencil,U argb,float z,U mask) override {
        device_test::Clear(color,depth,stencil,argb,z,mask);
    }
    void SetOutput(const gal::OutputContext& out) override {
        Trace('O',Id(out.colors[0]),Id(out.colors[1]),Id(out.depth),out.option28,out.option2c);
    }
    void ApplyCursor() override { Trace('A'); }
    void ShowCursor(bool show) override { Trace('S',show); }
    void SetCursor(const gal::CursorContext& ctx) override {
        Trace('K',ctx.hotspot.x,ctx.hotspot.y,Id(ctx.texture),ctx.texture.use_count());
    }
    void GetViewport(gal::Viewport& out) const override {
        View view{out.x,out.y,out.width,out.height,out.minDepth,out.maxDepth};
        ReadView(view);
        out = {view.x,view.y,view.w,view.h,view.lo,view.hi};
    }
    void SetViewport(const gal::Viewport& v) override {
        WriteView({v.x,v.y,v.width,v.height,v.minDepth,v.maxDepth});
    }
    void UnsetVertexBuffer(U i) override { Trace('U',i); }
    void Draw(const gal::DrawContext& d) override { Trace('D',d.topology,d.vertexCount,d.firstVertex); }
    void DrawIndexed(const gal::DrawIndexedContext& d) override {
        device_test::Draw('I',d.topology,d.minVertex,d.vertexCount,d.indexCount,d.firstIndex,d.baseVertex);
    }
    void SlotE8(const gal::DrawIndexedContext& d,uintptr_t a,uintptr_t b,uintptr_t c) override {
        device_test::Draw('X',d.topology,d.minVertex,d.vertexCount,d.indexCount,d.firstIndex,d.baseVertex);
        Trace('x',a,b,c);
    }
    std::shared_ptr<gal::PipelineState> GetPipelineState() const override { return state; }
    void Readback(const std::shared_ptr<gal::RenderTarget>& a, const std::shared_ptr<gal::Texture>& b) override {
        Trace('R',Id(a),Id(b));
    }
    void Stretch(const std::shared_ptr<gal::RenderTarget>& a, const std::shared_ptr<gal::RenderTarget>& b,
                 const RECT* from, const RECT* to, bool linear) override {
        Copy('H',Id(a),Id(b),from,to,linear);
    }
    void CopyTexture(const std::shared_ptr<gal::Texture>& a, const std::shared_ptr<gal::Texture>& b,
                     const RECT* from, const RECT* to) override {
        Copy('T',Id(a),Id(b),from,to,false);
    }
    void UpdateTexture(const std::shared_ptr<gal::Texture>& a, const std::shared_ptr<gal::Texture>& b) override {
        Trace('P',Id(a),Id(b));
    }

    const gal::Diagnostics& GetDiagnostics() const override { std::abort(); }
    void GetDisplayModes(unsigned,std::vector<gal::DisplayMode>&) const override { std::abort(); }
    const gal::OutputContext& GetHeadOutput(unsigned) const override { std::abort(); }
    gal::OutputContext& GetHeadOutput(unsigned) override { std::abort(); }
    void Reset() override { std::abort(); }
    void Reset(const gal::DeviceContext&) override { std::abort(); }
    gal::DeviceStatus Test() override { std::abort(); }
    void Present(U) override { std::abort(); }
    bool SetLayout(std::shared_ptr<gal::VertexFormat>) override { std::abort(); }
    void SetVertexBuffer(U,std::shared_ptr<gal::VertexBuffer>,U,U) override { std::abort(); }
    void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer>) override { std::abort(); }
    void UnsetIndexBuffer() override { std::abort(); }
    std::shared_ptr<gal::Texture> CreateTexture(const gal::TextureContext&) override { std::abort(); }
    std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<gal::CubeRenderTarget> CreateCubeRenderTarget(const gal::CubeRenderTargetContext&) override {
        std::abort();
    }
    std::shared_ptr<gal::DepthStencilTarget> CreateDepthStencilTarget(const gal::DepthStencilTargetContext&) override {
        std::abort();
    }
    std::shared_ptr<gal::VertexFormat> GetVertexFormat(unsigned) override { std::abort(); }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext&) override { std::abort(); }
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext&) override { std::abort(); }
    std::shared_ptr<gal::Query> CreateQuery(const gal::QueryContext&) override { std::abort(); }
    std::shared_ptr<gal::Effect> CreateEffect(const gal::EffectContext&) override { std::abort(); }
};

static CD3DDevice device;
static RendererProbe* renderer;
static CD3DDevice::Texture sheets[4];
static inline void Initialize() {
    gal::DeviceContext c(gal::DeviceContext::D3D9);
    c.heads.resize(2);
    renderer = static_cast<RendererProbe*>(gal::Device::Create<RendererProbe,RendererProbe>(c));
    Check(device.GetRenderer() == renderer);
    for (U i = 1; i <= 9; ++i) resources[i] = std::make_shared<U>(i);
    for (U i = 0; i < 2; ++i) {
        device.mColors[i] = std::make_shared<ColorSheet>(i+1);
        device.mDepths[i] = std::make_shared<DepthSheet>(i+3);
    }
    device.mDefaultColor = std::make_shared<ColorSheet>(5);
    device.mDefaultDepth = std::make_shared<DepthSheet>(6);
    for (U i = 1; i <= 3; ++i) sheets[i] = std::make_shared<TextureSheet>(i+6);
}
static inline void Finish() {
    device.mCursor = {};
    gal::Device::Destroy();
    for (U i = 1; i <= 9; ++i) Check(resources[i].use_count() == 1);
}
} // namespace device_test
