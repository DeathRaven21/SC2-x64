#include "skydome_fixture.h"
#include <optional>
#include "../src/moho/SkyDome.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/VertexFormat.h"

namespace skydome {
using namespace gpg::gal;
using namespace Moho;

struct Picture final : gpg::gal::Texture {
    Picture():Texture(TextureContext{}) {}
    TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return false; }
    void Bind(U stage) override { Print(6u); Print(stage); }
};
struct Sheet final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override {
        Print(7u);
        return serial%7 ? std::make_shared<Picture>() : nullptr;
    }
};
struct Resources final : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* w,bool fallback) override {
        Check(w!=nullptr);
        skydome::Texture(path,fallback);
        return std::make_shared<Sheet>();
    }
};
template<class Buffer,U kind>
struct Capture final : Buffer {
    explicit Capture(const typename Buffer::Context& ctx):Buffer(ctx) {}
    void* Lock(U start,U count,U flags) override {
        skydome::Lock(kind,start,count,flags);
        return kind==1 ? vertices:indices;
    }
    void Unlock() override { skydome::Unlock(kind); }
};
struct Gpu final : Device {
    DeviceContext context{DeviceContext::D3D9};
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override { return context; }
    std::shared_ptr<VertexFormat> GetVertexFormat(U type) override {
        Format(type);
        return std::make_shared<VertexFormatD3D9>(type,nullptr);
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        Check(c.count==8 && c.stride==12 && c.type==1 && c.usage==1 && !c.flag);
        return std::make_shared<Capture<VertexBuffer,1>>(c);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) override {
        Check(c.format==1 && c.count==36 && c.usage==1 && !c.flag);
        return std::make_shared<Capture<IndexBuffer,2>>(c);
    }
    void SetIndexBuffer(std::shared_ptr<IndexBuffer> index) { Check(bool(index)); Print(8u); }
    void SetVertexBuffer(U stream,std::shared_ptr<VertexBuffer> vb,U frequency,U start) {
        Check(vb && !stream && frequency==1 && !start);
        Print(9u);
    }
    void SetLayout(std::shared_ptr<VertexFormat> format) { Check(format && !format->Type()); Layout(); }
    Gpu* GetPipelineState() { return this; }
    void ClearTexture(U stage) { Print(10u); Print(stage); }
    void DrawIndexed(const DrawIndexedContext& c) {
        Draw(c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,c.baseVertex);
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<gpg::gal::Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Library final : ShaderBindings {
    ShaderStates sampler;
    std::vector<U> slots;
    int GetProgram(const std::string& file,const std::string& technique,const ShaderDefines& defs,
                   const std::string& state,U type,bool a,bool b) override {
        Check(defs.empty());
        Compile(file.c_str(),technique.c_str(),state.c_str(),type,a,b);
        return 13;
    }
    ShaderBinding GetBinding(int id,const std::string& name,const std::string& s) override {
        Binding(id,name.c_str(),s.c_str());
        slots.assign(stages,stages+(serial%4));
        return {&slots,&sampler};
    }
    void SetSampler(U stage,const ShaderStates* s) override {
        Check(s==&sampler);
        Print(11u); Print(stage);
    }
    void SetProgram(int id) override { Print(12u); Print(U(id)); }
    void SetViewProjection(const Matrix4& m) override { Print(m); }
};
struct Test {
    Gpu device;
    Library library;
    Resources resources;
    std::optional<draw::SkyDome> local;
    std::unique_ptr<draw::SkyDome> heap;
    draw::SkyDome& sky=serial&1 ? *(heap=std::make_unique<draw::SkyDome>()) : local.emplace();
    draw::Camera camera;
    void Bounds(const AxisAlignedBox& box,float y) { sky.SetBounds(box,y); }
    void Change(const std::string& path) { sky.SetTexture(path); }
    void Invalidate() { sky.OnChanged(nullptr); }
    void Release() { sky.Release(); }
    void DrawView(const Matrix4& m) {
        camera.matrices.viewProjection=m;
        Check(sky.Draw(device,library,resources,camera));
    }
};
} // namespace skydome

int main(int argc,char** argv) {
    return skydome::Run<skydome::Test>(argc>1?std::atoi(argv[1]):512);
}
