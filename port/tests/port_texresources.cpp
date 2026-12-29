#include "../src/moho/D3DTextureResource.h"
#include "gpg/MemBufferStream.h"
#include "texresources_fixture.h"

using namespace tex_test;
using namespace Moho;
namespace gal=gpg::gal;
using Bytes=gpg::MemBuffer<const char>;
static Bytes Read(const char* path) {
    Loading(path);
    if (missing) return {};
    return gpg::CopyMemBuffer(file.data(),U(file.size()));
}
static void Emit(const gal::TextureContext& c) {
    Data(c.name.c_str(),c.bytes.mBegin,c.bytes.Size(),c.source,c.type,c.usage,c.format,c.levels,
         c.skipLevels,c.width,c.height,c.option50);
}

struct Texture final : gal::Texture {
    explicit Texture(const gal::TextureContext& c) : gal::Texture(c) {
        context_.width=width;
        context_.height=height;
        context_.option50=option;
    }
    gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { std::abort(); }
    bool Unlock(U) override { std::abort(); }
    void Bind(U) override { std::abort(); }
};
struct DriverProbe final : gal::Device {
    gal::DeviceContext config;
    void Initialize(const gal::DeviceContext& c) { config=c; }
    const gal::DeviceContext& GetContext() const override { return config; }
    std::shared_ptr<gal::Texture> CreateTexture(const gal::TextureContext& c) override {
        Driver();
        Emit(c);
        if (driverFailure) return {};
        return std::make_shared<Texture>(c);
    }
    std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<gal::CubeRenderTarget> CreateCubeRenderTarget(const gal::CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<gal::DepthStencilTarget> CreateDepthStencilTarget(const gal::DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<gal::VertexFormat> GetVertexFormat(unsigned) override { std::abort(); }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext&) override { std::abort(); }
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext&) override { std::abort(); }
    std::shared_ptr<gal::Query> CreateQuery(const gal::QueryContext&) override { std::abort(); }
    std::shared_ptr<gal::Effect> CreateEffect(const gal::EffectContext&) override { std::abort(); }
};
static std::shared_ptr<RD3DTextureResource> loaded,finished;
static std::unique_ptr<RD3DTextureResource> direct;
static std::shared_ptr<Bytes> staged;
static gpg::DListNode ring;
struct Resources final : ID3DDeviceResources {
    U GetSkipLevels() const override { return skipLevels; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,Moho::ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher);
        Resolve(path,0,fallback);
        return loaded;
    }
} resources;
struct Handle : DeferredResource {
    std::string path;
    explicit Handle(const char* p) : path(p) {}
    const char* GetName() const override { return path.c_str(); }
    bool IsReady() const override { return ready; }
};
struct Host : ResourceFactoryHost {
    int count=0;
    void Register(ResourceFactoryBase&) override { ++count; }
    void Unregister(ResourceFactoryBase&) override { --count; }
    std::shared_ptr<DeferredResource> Request(const char* path,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RD3DTextureResource>());
        tex_test::Request(path);
        if (missingRequest) return {};
        return std::make_shared<Handle>(path);
    }
    std::shared_ptr<void> Get(const char*,Moho::ResourceWatcher*,gpg::RType*) override { std::abort(); }
} host;
static std::unique_ptr<CD3DTextureResourceFactory> factory;
static std::unique_ptr<CD3DDeferredTextureResourceFactory> deferred;
static void Setup() {
    gal::Device::Create<DriverProbe,DriverProbe>(gal::DeviceContext(gal::DeviceContext::D3D9));
    RegisterD3DTextureTypes();
    factory=std::make_unique<CD3DTextureResourceFactory>(resources,Read,&host);
    deferred=std::make_unique<CD3DDeferredTextureResourceFactory>(resources,&host);
    factory->Init();
    deferred->Init();
    auto* sheet=gpg::RTYPE_Of<ID3DTextureSheet>();
    Check(host.count==2 && sheet->mSize==sizeof(ID3DTextureSheet));
    Check(factory->mType->mSize==sizeof(RD3DTextureResource));
    Check(deferred->mType->mSize==sizeof(RD3DDeferredTextureResource));
    for (auto* f:{static_cast<ResourceFactoryBase*>(factory.get()),static_cast<ResourceFactoryBase*>(deferred.get())}) {
        Check(f->mPreloadType && f->mPreloadType==gpg::RTYPE_Of<Bytes>());
        Check(f->mType->mBases.size()==1 && f->mType->mBases.front().mType==sheet);
        std::printf("%s/%s/%s\n",f->mType->GetName(),sheet->GetName(),f->mPreloadType->GetName());
    }
}
static void Teardown() {
    factory.reset();
    deferred.reset();
    Check(!host.count);
    gal::Device::Destroy();
}
static void Invalid(const char* path) {
    Check(!factory->Load(path));
    Check(!factory->Preload(path));
}
static void Construct(const char* path) {
    loaded=factory->Load(path);
    staged=factory->Preload(path);
    finished=factory->Finalize(path,staged);
    direct=std::make_unique<RD3DTextureResource>(resources,path,file.data(),file.size());
    Check(loaded && finished && staged && direct->mContext.bytes.mBegin!=file.data());
    Check(staged->mData.use_count()==2 && finished->mContext.bytes.mBegin==staged->mBegin);
    for (auto* o:{loaded.get(),finished.get(),direct.get()}) {
        Check(o->Empty() && o->IsReady());
        Emit(o->mContext);
    }
    loaded->MoveToTailOf(&ring);
    Bytes view;
    for (unsigned j=0;j<2;++j) {
        view=*staged;
        Check(view.mBegin==staged->mBegin && view.mEnd==staged->mEnd);
        Check(view.mData.use_count()==3);
    }
    view={};
    auto alias=loaded;
    alias.reset();
    Check(loaded.use_count()==1 && staged->mData.use_count()==2);
}
static void Reject(ID3DTextureSheet& s) {
    U p=77;
    void* a=&p;
    gpg::MemBufferStream stream(4);
    Check(!s.Lock(p,a) && !s.LockRegion({},p,a) && !s.Unlock() && !s.Read(stream) && !s.Write(stream,true));
    Check(a==&p && p==77);
}
static void Query(ID3DTextureSheet& s) {
    const auto size=s.GetSize();
    const auto dims=s.GetDimensions();
    auto option50=s.GetOption50();
    Sheet(size.x,size.y,size.z,dims.first,dims.second,option50,bool(s.GetTexture()));
}
static void InitialView(const char* path) {
    // An occupied prefetcher holds this handle pending throughout the test.
    // Foreground completion should use the same name and fallback policy,
    // once, without changing the reference trace for deferred polling.
    struct Foreground final : ID3DDeviceResources {
        unsigned reads=0;
        std::string name;
        U GetSkipLevels() const override { return skipLevels; }
        std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* p,Moho::ResourceWatcher* watcher,
                                                    bool fallback) override {
            Check(!watcher && fallback);
            ++reads;
            name=p;
            return loaded;
        }
    } device;
    auto handle=std::make_shared<Handle>(path);
    RD3DDeferredTextureResource sheet(device,handle);
    Check(!sheet.IsReady() && !device.reads);
    sheet.FinishLoad();
    Check(sheet.IsReady() && sheet.ByteCount()==file.size() && !handle->IsReady());
    sheet.FinishLoad();
    Check(device.reads==1 && device.name==path);
}

static void Deferred(const char* path) {
    InitialView(path);
    missingRequest=true;
    auto noHandle=deferred->Load(path);
    Check(noHandle && !noHandle->IsReady());
    noHandle->FinishLoad();
    Check(!noHandle->IsReady());
    missingRequest=false;
    auto d=deferred->Load(path);
    Check(!d->IsReady() && d->ByteCount()==0);
    Reject(*d);
    Query(*d);
    ready=true;
    Check(d->ByteCount()==file.size() && loaded.use_count()==2);
    Query(*d);
    Check(d->IsReady() && d->ByteCount()==0);
    Reject(*d);
    Check(!deferred->Preload(path) && !deferred->Finalize(path,staged));
    d.reset();
    Check(loaded.use_count()==1 && staged.use_count()==1);
}
static void Operate(unsigned i) {
    Emit(loaded->mContext);
    missing=true;
    loaded->Reload(Read);
    Query(*loaded);
    missing=false;
    file.front()^=17;
    loaded->Reload(Read);
    Query(*loaded);
    Reject(*finished);
    Check(finished->Create());
    Query(*finished);
    driverFailure=true;
    Check(!direct->Create() && !direct->GetTexture() && direct->mContext.bytes.Size()==0);
    driverFailure=false;
    direct->SetBytes(*staged);
    if (i%2) Reject(*direct);
    Query(*direct);
    driverFailure=true;
    loaded->Reload(Read);
    Check(!loaded->GetTexture());
    Emit(loaded->mContext);
    driverFailure=false;
}
static void Destruct() {
    loaded.reset();
    direct.reset();
    finished.reset();
    Check(staged->mData.use_count()==1 && ring.Empty());
    staged.reset();
}

#include "texresources_script.inc"
int main(int argc,char** argv) {
    return Exercise(argc>1?std::atoi(argv[1]):512);
}
