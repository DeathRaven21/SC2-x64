#include "gpg/GraphicsDevice.h"
#include "device_fixture.h"
#include "gpg/EffectContext.h"
using namespace gpg::gal;

static std::shared_ptr<unsigned> refs[7];
template<class T> static std::shared_ptr<T> Ref(U i) {
    return std::shared_ptr<T>(refs[i],reinterpret_cast<T*>(refs[i].get()));
}
template<class T> static U Id(const std::shared_ptr<T>& r) {
    return r ? *reinterpret_cast<const unsigned*>(r.get()) : 0;
}
static U expected;
template<unsigned Api> struct Probe final : Device {
    DeviceContext c;
    Probe() {
        if (Device::GetInstance()) std::abort();
        Event(10 + Api);
    }
    void Initialize(const DeviceContext& context) {
        if (Device::GetInstance() != this || context.api != Api) std::abort();
        c = context;
        Event(20 + Api);
    }
    ~Probe() override {
        if (Device::GetInstance() != this) std::abort();
        Event(30 + Api);
    }
    const DeviceContext& GetContext() const override { return c; }
    std::shared_ptr<Effect> CreateEffect(const EffectContext& t) override {
        CheckFactory(9,t.source,expected); return Ref<Effect>(wanted);
    }
    std::shared_ptr<Texture> CreateTexture(const TextureContext& t) override {
        CheckFactory(10,t.width,expected); return Ref<Texture>(wanted);
    }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext& t) override {
        CheckFactory(11,t.width,expected); return Ref<RenderTarget>(wanted);
    }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext& t) override {
        CheckFactory(12,t.edge,expected); return Ref<CubeRenderTarget>(wanted);
    }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext& t) override {
        CheckFactory(13,t.width,expected); return Ref<DepthStencilTarget>(wanted);
    }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned i) override {
        CheckFactory(14,i,expected); return Ref<VertexFormat>(wanted);
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& t) override {
        CheckFactory(15,t.count,expected); return Ref<VertexBuffer>(wanted);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& t) override {
        CheckFactory(16,t.count,expected); return Ref<IndexBuffer>(wanted);
    }
    std::shared_ptr<Query> CreateQuery(const QueryContext& t) override {
        CheckFactory(17,t.type,expected); return Ref<Query>(wanted);
    }
};
static bool Start(unsigned api) {
    DeviceContext c{DeviceContext::API(api)};
    Device* d = Device::Create<Probe<1>,Probe<2>>(c);
    if (d != Device::GetInstance() || bool(d) != Device::IsReady()) std::abort();
    return d;
}
static void Finish() { Device::Destroy(); }
static U Make(U k) {
    expected = k;
    switch (op) {
    case 9: { EffectContext t; t.source=k; return Id(CreateEffect(t)); }
    case 10: { TextureContext t; t.width=k; return Id(CreateTexture(t)); }
    case 11: return Id(CreateRenderTarget({k,0,2}));
    case 12: return Id(CreateCubeRenderTarget({k,0}));
    case 13: return Id(CreateDepthStencilTarget({k,0}));
    case 14: return Id(GetVertexFormat(k));
    case 15: return Id(CreateVertexBuffer({1,k,0,2}));
    case 16: return Id(CreateIndexBuffer(IndexBufferContext(k)));
    default: return Id(CreateQuery({k,0}));
    }
}
static void Counts() {
    for (auto& r : refs) std::printf("%ld ",r.use_count());
}
static void Dump(const OutputContext& c) {
    PrintOutput(Id(c.cube),c.face,Id(c.colors[0]),Id(c.colors[1]),Id(c.depth),c.option28,c.option2c,c.option30);
}
static OutputContext Build(const Request& q) {
    using D = DepthStencilTarget;
    using C = RenderTarget;
    switch (q.mode) {
    case 1: return {Ref<C>(q.first),Ref<D>(q.depth),q.x,q.y};
    case 2: return {Ref<CubeRenderTarget>(q.first),q.face,Ref<D>(q.depth),q.x,q.y};
    case 3: return {Ref<C>(q.first),Ref<C>(q.second),Ref<D>(q.depth),q.x,q.y};
    default: return {};
    }
}
static void Apply(const Request& q) {
    auto out = Build(q);
    Dump(out);
    out.option30 = q.z;
    OutputContext copy(out), prev;
    auto d = Device::GetInstance();
    d->GetOutput(prev);
    Dump(prev);
    d->SetOutput(copy);
    d->SetOutput(out);
    d->GetOutput(prev);
    Dump(prev);
    Counts();
}
#include "device_script.inc"
int main(int argc, char** argv) {
    for (unsigned j=1; j<7; ++j) refs[j] = std::make_shared<unsigned>(j);
    return Run(argc > 1 ? std::atoi(argv[1]) : 12000);
}
