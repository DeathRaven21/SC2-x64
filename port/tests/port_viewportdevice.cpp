#include "renviewport_native.h"
#include "viewportdevice_fixture.h"
#include "cd3d_probe.h"
#undef Check
#include "../src/moho/SkyDome.h"

namespace renview {
namespace gal=gpg::gal;
struct Color final : gal::RenderTarget {
    U tag;
    Color(const gal::RenderTargetContext& spec,U n) : RenderTarget(spec),tag(n) {}
    ~Color() override { Released(tag); }
    void Bind(U) override { std::abort(); }
    void* GetDC() const override { return nullptr; }
};
struct Depth final : gal::DepthStencilTarget {
    U tag;
    Depth(const gal::DepthStencilTargetContext& spec,U n) : DepthStencilTarget(spec),tag(n) {}
    ~Depth() override { if (tag<100) Released(tag); }
    void Bind(U) override { std::abort(); }
};
struct Refraction final : ID3DRenderTarget {
    U tag;
    explicit Refraction(U n) : tag(n) {}
    ~Refraction() override { Released(tag); }
    std::shared_ptr<gal::RenderTarget> GetTarget() const override { std::abort(); }
};
struct TargetPool : Pool {
    std::shared_ptr<ID3DRenderTarget> CreateRenderTarget(U w,U h,U format) override {
        auto tag=AllocateTarget('R',w,h,format);
        return tag?std::make_shared<Refraction>(tag):nullptr;
    }
};
struct Backend final : device_test::RendererProbe {
    gal::OutputContext outputs[2];
    Backend() {
        c.heads.resize(2);
        for (U i=0;i<2;++i) {
            c.heads[i].sampleType=Samples(i);
            c.heads[i].sampleQuality=1;
            outputs[i].depth=std::make_shared<Depth>(gal::DepthStencilTargetContext{},100+i);
        }
    }
    gal::OutputContext& GetHeadOutput(U i) override { return outputs[i]; }
    std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext& spec) override {
        Check(spec.asTexture && !spec.sampleType && !spec.sampleQuality && !spec.option1c);
        auto tag=AllocateTarget('C',spec.width,spec.height,spec.format);
        return tag?std::make_shared<Color>(spec,tag):nullptr;
    }
    std::shared_ptr<gal::DepthStencilTarget> CreateDepthStencilTarget(
            const gal::DepthStencilTargetContext& spec) override {
        Check(!spec.asTexture && !spec.sampleType && !spec.sampleQuality && spec.option1c==1 && !spec.option20);
        auto tag=AllocateTarget('Z',spec.width,spec.height,spec.format);
        return tag?std::make_shared<Depth>(spec,tag):nullptr;
    }
};
struct DecalPass final : RenderViewportHost::Decals {
    void Prepare() override { std::printf(" decals"); }
    void ReleaseTargets() override { std::printf(" drop"); }
};
template<class T,class R> static U Tag(const std::shared_ptr<R>& p) {
    return p?static_cast<T&>(*p).tag:0;
}
struct Native final : Host {
    Backend backend;
    STIMap map{MapSize().width,MapSize().height};
    mutable draw::SkyDome sky;
    mutable DecalPass decals;
    Native() : Host(std::make_unique<TargetPool>()) { Create(true,false,"world",SizeOf(0),trial&1); }
    gal::Renderer& Renderer() override { return backend; }
    WindowSize HeadSize(U i) override { auto s=SizeOf(i);return {s.width,s.height}; }
    World GetWorld() const override {
        if (!Attached()) return {};
        return {&map,&sky,DecalsEnabled()?&decals:nullptr};
    }
    bool HasUI() const override { return UI(); }
    void SetFrameSize(U i,U w,U h) override { FrameSize(i,w,h); }
    void SetDisplaySize(U w,U h) override { DisplaySize(w,h); }
    CD3DFont::Ptr GetFont(int height,const char* name) override {
        Check(height==12 && !std::strcmp(name,"Courier New"));
        std::printf(" font");
        return {};
    }
    void InitializeRanges(RangeRenderer& r) override { Check(&r==&view->ranges);std::printf(" ranges"); }
    void InitializeVision(draw::VisionGeometry& v) override { Check(&v==&view->vision);std::printf(" vision"); }
    void InitializeBloom(draw::BloomRenderer& b,U head,U w,U h) override {
        Check(&b==&view->bloom[head] && int(w)==SizeOf(head).width && int(h)==SizeOf(head).height);
        Bloom(head);
    }
    void ResetMeshes(bool full) override { MeshReset(full); }
    void State() {
        Check(!draw::SceneFrameTime::completed && view->shadow.fidelity==-1);
        std::printf(" A%d,%d",bool(view->atlas),bool(view->batch));
        const auto& t=view->targets;
        for (U i=0;i<2;++i)
            Targets(i,Tag<Refraction>(t.refraction[i]),Tag<Depth>(t.depth[i]),
                    Tag<Color>(t.linearDepth[i]),Tag<Color>(t.temporary[i]),Tag<Color>(t.visibility[i]));
    }
    void CreateDevice(bool initial) {
        draw::SceneFrameTime::completed=123;
        view->shadow.fidelity=42;
        view->OnDeviceCreated(initial);
        State();
    }
    void Lose(bool final) {
        view->OnDeviceLost(final);
        State();
    }
};
} // namespace renview
int main(int argc,char** argv) {
    return renview::DeviceCases<renview::Native>(argc,argv);
}
