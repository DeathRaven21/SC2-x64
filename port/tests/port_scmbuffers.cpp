#include "scmbuffers_fixture.h"
#include "../src/moho/ScmResource.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/GraphicsDevice.h"

namespace scmgpu {
using namespace gpg::gal;
using Moho::RScmResource;
static U failure=0;
template<class Base,U Kind> struct Buffer final : Base {
    explicit Buffer(const typename Base::Context& c):Base(c) {}
    void* Lock(U offset,U size,U flags) override {
        return failure==Kind+3 ? nullptr : scmgpu::Lock(Kind,offset,size,flags);
    }
    void Unlock() override { scmgpu::Unlock(Kind); }
    ~Buffer() override { Drop(Kind); }
};
struct Token {
    U type;
    explicit Token(U t):type(t) {}
    ~Token() { Drop(type); }
};
struct Probe final : Device {
    mutable DeviceContext context;
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override {
        context.api=DeviceContext::API(api);
        context.supportsInstancing=failure!=1;
        return context;
    }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned type) override {
        Event(type);
        auto p=std::make_shared<Token>(type);
        return {p,reinterpret_cast<VertexFormat*>(p.get())};
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        Check(c.type==2 && c.usage==1 && !c.flag);
        if (failure==2) return {};
        InitBuffer(VB,c.count,c.stride);
        return std::make_shared<Buffer<VertexBuffer,VB>>(c);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) override {
        Check(c.format==1 && c.usage==1 && !c.flag);
        if (failure==3) return {};
        InitBuffer(IB,c.count,2);
        return std::make_shared<Buffer<IndexBuffer,IB>>(c);
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Native {
    static auto Load(const std::string& name) {
        return RScmResource::Create(name.c_str(),gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
    }
    static void Publish(const std::string& name,bool create,bool discard) {
        auto mesh=Load(name);
        Check(mesh && !mesh->Uploaded());
        if (discard) mesh->DiscardImage();
        else Check(mesh->Upload(create));
        Check(mesh->Uploaded() && mesh->Upload() && !mesh->Bytes().mBegin && !mesh->Indices());
        Check(bool(mesh->Format())==!discard && bool(mesh->FormatWithStream2())==!discard);
        Check(bool(mesh->VerticesBuffer())==(create && !discard));
        Check(bool(mesh->IndicesBuffer())==(create && !discard));
        Check(!std::strcmp(mesh->BoneNames()[0],file.data()+64));
    }
};
static void Retry() {
    Generate(3);
    auto mesh=Native::Load("/test/retry.scm");
    Check(mesh && !mesh->Upload());
    Device::Create<Probe,Probe>(DeviceContext(DeviceContext::D3D9));
    api=1;
    for (failure=1;failure<=5;++failure) {
        Check(!mesh->Upload() && !mesh->Uploaded() && mesh->Bytes().mBegin);
        Check(!mesh->IndicesBuffer() && !mesh->VerticesBuffer());
    }
    failure=0;
    Check(mesh->Upload() && mesh->Uploaded());
}
} // namespace scmgpu
int main(int argc,char** argv) {
    scmgpu::Retry();
    auto result=scmgpu::Run<scmgpu::Native>(argc,argv);
    gpg::gal::Device::Destroy();
    return result;
}
