#pragma once
#include "cd3d_probe.h"
#undef Check
#include "../src/moho/ParticleDraw.h"
#include "../src/moho/ParticleCommands.h"
#include "../src/moho/QuadBuffers.h"
#include "gpg/RenderTargets.h"
#include "gpg/Texture.h"
#include "particle_render_fixture.h"

namespace render64 {
using namespace Moho;
using namespace rendertest;
namespace gal=gpg::gal;

struct Native final : gal::Texture {
    U id;
    explicit Native(U value) : gal::Texture({}),id(value) {}
    gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { std::abort(); }
    bool Unlock(U) override { std::abort(); }
    void Bind(U stage) override { rendertest::Bind(id,stage); }
};
struct Surface final : ID3DTextureSheet {
    U id;
    std::shared_ptr<Native> texture;
    gpg::Vector3 GetSize() const override { return {}; }
    bool IsReady() const override { return Ready(id); }
    std::shared_ptr<gal::Texture> GetTexture() const override { return texture; }
};
struct Target final : gal::RenderTarget {
    void Bind(U stage) override { rendertest::Bind(7,stage); }
    void* GetDC() const override { std::abort(); }
};
struct Color final : ID3DRenderTarget {
    std::shared_ptr<gal::RenderTarget> GetTarget() const override { return std::make_shared<Target>(); }
};
struct Pipeline final : gal::PipelineState {
    void ClearTexture(DWORD stage) override { rendertest::Bind(0,stage); }
    void SetColorWrite(bool,bool) override { std::abort(); }
    void Defaults() override { std::abort(); }
    void Invalidate() override { std::abort(); }
    void ClearTextures() override { std::abort(); }
    void SetWireframe(bool) override { std::abort(); }
    void SetFog(bool,const D3DMATRIX*,float,float,D3DCOLOR) override { std::abort(); }
    void SetClipPlane(DWORD,bool,const D3DXVECTOR3*,const D3DXVECTOR3*,const D3DXMATRIX*) override { std::abort(); }
    void BeforeTechnique() override { std::abort(); }
    void AfterTechnique() override { std::abort(); }
};
struct Backend : device_test::RendererProbe {
    std::shared_ptr<Pipeline> pipeline=std::make_shared<Pipeline>();
    std::shared_ptr<gal::PipelineState> GetPipelineState() const override { return pipeline; }
    void DrawIndexed(const gal::DrawIndexedContext& d) override {
        rendertest::Draw(d.topology,d.minVertex,d.vertexCount,d.indexCount,d.firstIndex,d.baseVertex);
    }
};

struct Shaders final : D3DShaderLibrary {
    ShaderStates samplers[4];
    void Load() override {}
    void SetViewProjection(const gpg::Matrix4& matrix) override {
        std::printf("K%08x ",Hash(&matrix,sizeof(matrix)));
    }
    void SetTime(float value) override { std::printf("T%08x ",Bits(value)); }
    void SetAnisotropicFiltering(unsigned) override {}
    int GetProgram(const std::string&,const std::string& name,const ShaderDefines&,
                   const std::string& state,unsigned format,bool,bool) override {
        return Compile(name.c_str(),state.c_str(),format);
    }
    ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        auto i=Binding(id,name.c_str(),sampler.c_str());
        samplers[i]={{11+i,0,0}};
        return {stages+i,samplers+i};
    }
    void SetProgram(int id) override { Program(id); }
    void SetSampler(U stage,const ShaderStates* s) override { Sampler(stage,s->front().state); }
};

struct Layout final : ID3DVertexFormat {
    U GetStreamCount() const override { return 1; }
    U GetStride(U) const override { return 60; }
    void Bind() override { std::abort(); }
};
struct Stream final : ID3DVertexStream {
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { return {}; }
    void* Lock(U first,U count,bool append,bool discard) override {
        return rendertest::Lock(first,count,append,discard);
    }
    void Unlock() override { rendertest::Unlock(); }
};
struct Vertices final : ID3DVertexSheet {
    mutable Stream stream;
    ~Vertices() override { Deleted(); }
    ID3DVertexStream* GetStream(U index) const override { Require(!index); return &stream; }
    U GetCount() const override { return 1000; }
    void Bind() override { Geometry(1,true); }
    void Unbind() override { Geometry(1,false); }
};
struct Indices final : ID3DIndexSheet {
    U GetCount() const override { return 6*16384; }
    void Bind() override { Geometry(2,true); }
    void Unbind() override { Geometry(2,false); }
};
inline std::shared_ptr<Surface> sheets[5];
inline ParticleTexturePtr tex[5];
struct Resources : D3DDeviceServices {
    Layout layout;
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U,U,U,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(const char* path,Moho::ResourceWatcher* watcher,bool fallback) override {
        Require(!watcher && fallback);
        return sheets[std::atoi(path)];
    }
    ID3DVertexFormat* GetVertexFormat(U id) override {
        Format(id);
        return &layout;
    }
    ID3DVertexSheet* CreateVertexSheet(U usage,U count,ID3DVertexFormat* f) override {
        Require(f==&layout);
        Created(usage,count);
        return new Vertices;
    }
};

template<class Device=Backend,class Pool=Resources> void Start() {
    gal::Device::Create<Device,Device>(gal::DeviceContext(gal::DeviceContext::D3D9));
    auto& device=CD3DDevice::Get();
    device.mShaders=std::make_unique<Shaders>();
    device.SetResources(std::make_unique<Pool>());
    QuadBuffers::Get().ResetIndices(std::make_unique<Indices>());
    for (int i=1;i<5;++i) sheets[i]=std::make_shared<Surface>();
    std::sort(sheets+1,sheets+5,std::owner_less<std::shared_ptr<Surface>>{});
    for (U i=1;i<5;++i) {
        sheets[i]->id=i;
        sheets[i]->texture=std::make_shared<Native>(i);
        tex[i].reset(new CParticleTexture(std::to_string(i).c_str()));
        Require(CParticleTexture::Resolve(tex[i].get())==sheets[i]);
    }
}
inline void Verify() {
    for (int i=1;i<5;++i) Require(tex[i]->mRefCount==1 && sheets[i].use_count()==2 &&
                                  sheets[i]->texture.use_count()==1);
    Require(!locked);
}
inline void Stop() {
    Verify();
    for (auto& t:tex) t.reset();
    for (auto& ptr:sheets) ptr.reset();
    QuadBuffers::Get().ResetIndices();
    auto& device=CD3DDevice::Get();
    device.SetResources({});
    device.mShaders.reset();
    gal::Device::Destroy();
}
} // namespace render64
