#include "d3dsheets_probe.h"
#include "../src/moho/D3DDeviceResources.h"
#include "gpg/Log.h"
#include "gpg/RenderTargets.h"
#include "d3dpool_fixture.h"

namespace pool {
using namespace Moho;
using device_test::device;
namespace gal=gpg::gal;
struct LogSink : gpg::LogTarget {
    void OnMessage(int,const std::string& msg,const std::vector<std::string>&,int) override {
        Log(msg.c_str());
    }
};
struct Shaders final : D3DShaderLibrary {
    void Recompile() override { Trace('H'); }
    void Load() override { std::abort(); }
    void SetAnisotropicFiltering(U) override { std::abort(); }
};
static U live;
template<class T> struct ItemBase : T {
    U number;
    template<class C> ItemBase(const C& c,U n) : T(c),number(n) { ++live; }
    ~ItemBase() override { --live; }
    void Bind(U) override { std::abort(); }
};
template<class T> struct Item final : ItemBase<T> { using ItemBase<T>::ItemBase; };
template<> struct Item<gal::RenderTarget> final : ItemBase<gal::RenderTarget> {
    using ItemBase::ItemBase;
    void* GetDC() const override { std::abort(); }
};
template<> struct Item<gal::Texture> final : ItemBase<gal::Texture> {
    using ItemBase::ItemBase;
    gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { std::abort(); }
    bool Unlock(U) override { std::abort(); }
};
template<class T> static U Number(const std::shared_ptr<T>& p) {
    return p ? static_cast<Item<T>*>(p.get())->number : 0;
}
struct Backend : sheets::Backend {
    std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext& c) override {
        U n=Image('C',c.width,c.height,c.format,0,0,c.sampleType,c.sampleQuality,0,c.option1c,c.asTexture);
        if (!n) return {};
        return std::make_shared<Item<gal::RenderTarget>>(c,n);
    }
    std::shared_ptr<gal::DepthStencilTarget> CreateDepthStencilTarget(const gal::DepthStencilTargetContext& c) override {
        U n=Image('D',c.width,c.height,c.format,0,0,c.sampleType,c.sampleQuality,c.option20,c.option1c,c.asTexture);
        if (!n) return {};
        return std::make_shared<Item<gal::DepthStencilTarget>>(c,n);
    }
    std::shared_ptr<gal::Texture> CreateTexture(const gal::TextureContext& c) override {
        U n=Image('T',c.width,c.height,c.format,c.source,c.type,c.usage,c.levels,c.skipLevels,c.option50,false);
        if (!n) return {};
        return std::make_shared<Item<gal::Texture>>(c,n);
    }
    void Readback(const std::shared_ptr<gal::RenderTarget>& c,const std::shared_ptr<gal::Texture>& t) override {
        Trace('R',Number(c),Number(t));
    }
    void UpdateTexture(const std::shared_ptr<gal::Texture>& a,const std::shared_ptr<gal::Texture>& b) override {
        Trace('P',Number(a),Number(b));
    }
};

static CDiskWatchHost watch;
static LogSink logger;
static CD3DDeviceResources* pool;
static std::unique_ptr<CD3DVertexStream> loan;
static std::unique_ptr<CD3DVertexSheet> vertices[3];
static std::unique_ptr<CD3DIndexSheet> indices[3];
static CD3DDevice::Texture textures[6];
static CD3DDevice::Color colors[3];
static CD3DDevice::Depth depths[3];

static void Start() {
    gal::DeviceContext c(gal::DeviceContext::D3D9);
    gal::Device::Create<Backend,Backend>(c);
    gpg::GetLogBuffer()->AddTarget(&logger);
}
static void Begin(bool shaders) {
    D3DResourceCalls calls{};
    calls.watch=&watch;
    auto resources=std::make_unique<CD3DDeviceResources>(std::move(calls));
    pool=resources.get();
    device.SetResources(std::move(resources));
    if (shaders) device.mShaders=std::make_unique<Shaders>();
    Check(!watch.Empty() && pool->mDevice==&device);
}
static void BuildGeometry(U type,U count,U usage) {
    auto* layout=pool->GetVertexFormat(type);
    Check(layout==pool->GetVertexFormat(type));
    loan.reset(pool->CreateVertexStream(usage,1,count,layout));
    ID3DVertexStream* shared[]{nullptr,loan.get()};
    vertices[0].reset(pool->CreateVertexSheet(0,count,layout));
    vertices[1].reset(pool->CreateVertexSheet(1,count+5,layout));
    vertices[2].reset(pool->CreateVertexSheet(0,count,layout,shared));
    indices[0].reset(pool->CreateIndexSheet(0,count));
    indices[1].reset(pool->CreateIndexSheet(1,count+6));
    indices[2].reset(pool->CreateIndexSheet(usage,count+9));
}
static void BuildTargets(U w,U h,U fmt) {
    colors[0]=pool->CreateRenderTarget(w,h,fmt);
    gal::RenderTargetContext c;
    c.width=w+1; c.height=h+2; c.format=fmt;
    c.asTexture=false; c.sampleType=3; c.sampleQuality=6; c.option1c=1;
    colors[1]=pool->CreateRenderTarget(c);
    depths[0]=pool->CreateDepthStencil(w,h,fmt);
    depths[1]=pool->CreateDepthStencil(w+2,h+1,fmt);
    fail=true;
    colors[2]=pool->CreateRenderTarget(16,32,fmt);
    depths[2]=pool->CreateDepthStencil(17,32,fmt);
    fail=false;
    Trace('A',bool(colors[2]),bool(depths[2]));
}
static void BuildTextures(U w,U h,U fmt,U usage,bool alt) {
    textures[0]=pool->CreateDynamicTexture(w,h,fmt);
    textures[1]=pool->CreateDynamicTexture(w+1,h,fmt);
    textures[2]=pool->CreateTexture(w,h,fmt,false);
    textures[3]=pool->CreateTexture(w,h,fmt,true);
    textures[4]=pool->CreateTextureWithUsage(w+3,h+3,fmt,usage,alt);
    fail=true;
    textures[5]=pool->CreateTexture(w,h,fmt);
    fail=false;
}
static void Inspect() {
    for (auto& c:colors) Trace('c',c ? Number(c->GetTarget()) : 0);
    for (auto& d:depths) Trace('d',d ? Number(d->GetDepth()) : 0);
    for (auto& t:textures) Trace('t',t ? Number(t->GetTexture()) : 0);
    for (auto& v:vertices) for (U slot:{0u,1u})
        Trace('v',v ? sheets::Id(v->GetStream(slot)->GetBuffer()) : 0);
    for (auto& i:indices) Trace('i',i ? sheets::Id(i->GetBuffer()) : 0);
}
static void Transfer(U mode) {
    pool->UpdateTexture(textures[0],textures[2]);
    bool ok=pool->Slot54(mode,~mode,textures[2]);
    Trace('q',ok,textures[2].use_count(),pool->Slot54(0,0,nullptr));
    auto previous=mode==0 ? nullptr : textures[mode==1 ? 2 : 4];
    auto out=pool->Readback(*colors[0],previous);
    Trace('r',out==previous,Number(out->GetTexture()));
}
static void Lose() { pool->LoseResources(); }
static void Restore(bool initial) { pool->RestoreResources(initial); }
static void RemoveOne() {
    colors[1].reset(); depths[1].reset(); textures[1].reset();
    vertices[1].reset(); indices[1].reset();
}
static void End() {
    for (auto& v:vertices) v.reset();
    for (auto& i:indices) i.reset();
    loan.reset();
    pool->ShutdownResources();
    device.SetResources(nullptr);
    device.mShaders.reset();
    Check(watch.Empty());
    for (auto& c:colors) c.reset();
    for (auto& d:depths) d.reset();
    for (auto& t:textures) t.reset();
    Check(!live && !sheets::live);
}
static void Stop() {
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    sheets::Stop();
}
} // namespace pool
#include "d3dpool_script.inc"
int main(int argc,char** argv) { return pool::Run(argc>1 ? std::atoi(argv[1]) : 1024); }
