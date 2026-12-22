#include "gpg/GraphicsDevice.h"
#include "vformat_fixture.h"
#include "gpg/Float16.h"

static U Half(U bits) { return FloatToHalf(floats::FromBits(bits)); }

struct Probe final : Device {
    mutable DeviceContext context;
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override {
        context.api=DeviceContext::API(sample.api);
        context.supportsInstancing=ReadCapability();
        context.supportsFloat16=(sample.capabilities>>13)&1;
        return context;
    }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned type) override {
        floats::Print(type);
        if (sample.fail) return {};
        auto id=std::make_shared<U>(type);
        return std::shared_ptr<VertexFormat>(id,reinterpret_cast<VertexFormat*>(id.get()));
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext&) override { std::abort(); }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};

static MeshFormatter* formats[]{new HardwareVertexFormatterFW_D3D9,
    new HardwareVertexFormatterVW_D3D9,new HardwareVertexFormatterD3D10};
static void Id(const std::shared_ptr<VertexFormat>& v) {
    Check(v.use_count()==(sample.fail ? 0 : 1));
    floats::Print(v ? *reinterpret_cast<const U*>(v.get()) : 0u);
}
static void ProbeFormats() {
    MeshFormatter::hardwareInstancing=(sample.capabilities>>15)&1;
    MeshFormatter::allowFloat16=(sample.capabilities>>14)&1;
    reads=0;
    const auto* f=MeshFormatter::Select(sample.influences);
    U which=0;
    if (f) {
        while (which<3 && typeid(*formats[which])!=typeid(*f)) ++which;
        Check(which!=3);
        ++which;
    }
    floats::Print(which);
    floats::Print(reads);
    floats::Print(U(MeshFormatter::CanInstance9()));
    floats::Print(U(MeshFormatter::CanFloat16()));
    for (const auto* p : formats) {
        floats::Print(U(p->Supports(sample.influences)));
        Id(p->Format());
        Id(p->FormatWithStream2());
    }
    floats::Print(reads);
}
static void Pack(U which, int stream, void* dest) {
    floats::Print(formats[which]->Stride(stream));
    formats[which]->Pack(stream,dest,sample.vertex);
}
int main(int argc,char** argv) {
    Device::Create<Probe,Probe>(DeviceContext(DeviceContext::D3D9));
    int result=Run(argc>1 ? std::atoi(argv[1]) : 100);
    for (auto* f : formats) delete f;
    Device::Destroy();
    return result;
}
