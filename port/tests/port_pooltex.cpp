#include "d3dsheets_probe.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/Disk.h"
#include "../src/moho/D3DDeviceResources.h"
#include "gpg/Log.h"
#include "gpg/MemBufferStream.h"
#include "pooltex_fixture.h"

namespace pool {
using namespace Moho;
namespace gal=gpg::gal;
struct LogSink : gpg::LogTarget {
    void OnMessage(int,const std::string& msg,const std::vector<std::string>&,int) override {
        Log(msg.c_str());
    }
};
struct Backend final : sheets::Backend {
    std::shared_ptr<gal::Texture> CreateTexture(const gal::TextureContext& c) override {
        Upload(c.name.c_str(),c.bytes.mBegin,c.bytes.Size(),c.source,c.usage,c.skipLevels);
        return {};
    }
};
struct Handle final : DeferredResource {
    std::string name;
    explicit Handle(const char* p) : name(p) {}
    const char* GetName() const override { return name.c_str(); }
    bool IsReady() const override { return ready; }
};
// The x86 transcript identifies each synthetic watcher by a 32-bit token.
// Keep the native pointer intact across the resource pool and host call.
struct Observer final : ResourceWatcher {
    U token=0;
    void OnChanged(const char*) override { std::abort(); }
};
static Observer observer;
struct Host final : ResourceFactoryHost {
    ResourceFactoryBase* factories[2]{};
    U count=0;
    std::shared_ptr<void> held;
    void Register(ResourceFactoryBase& f) override {
        Check(count<2);
        factories[count++]=&f;
    }
    void Unregister(ResourceFactoryBase& f) override {
        Check(count && factories[--count]==&f);
    }
    std::shared_ptr<void> Get(const char* key,Moho::ResourceWatcher* watcher,gpg::RType* type) override {
        bool deferred=type==factories[1]->mType;
        auto* f=factories[deferred];
        Check(type==f->mType);
        Check(!watcher || watcher==&observer);
        if (!Lookup(key,watcher ? observer.token : 0,deferred)) return {};
        bool keep=!deferred && std::strcmp(key,alias)==0;
        if (keep && held) return held;
        auto r=f->LoadResource(key,type);
        if (keep) held=r;
        return r;
    }
    std::shared_ptr<DeferredResource> Request(const char* key,gpg::RType* type) override {
        Check(type==factories[0]->mType);
        RequestPath(key);
        return requestFailed ? nullptr : std::make_shared<Handle>(key);
    }
};
static void TestObservers() {
    struct Sink final : ResourceWatcher {
        std::string last;
        unsigned calls=0;
        void OnChanged(const char* name) override { ++calls; last=name; }
    } sink;
    CDiskWatchHost events;
    ResourceHooks hooks;
    hooks.manual=true;
    hooks.resolve=[](const char* key) { return std::string("virt")+key+".bin"; };
    ResourceManager loader(&events,hooks);
    D3DResourceCalls calls{};
    calls.watch=&events;
    calls.resources=&loader;
    calls.read=[](const char*) { return gpg::CopyMemBuffer("abc",3); };
    CD3DDeviceResources textures(std::move(calls));
    textures.RegisterTextureFactories();
    loader.Initialize();
    auto file=textures.LoadTexture("/watch",&sink,false);
    auto same=textures.LoadTexture("VIRT/WATCH.BIN",&sink,false);
    Check(file && file==same);
    events.Notify({"virt/WATCH.bin",3,0});
    Check(sink.calls==1 && sink.last=="/watch");
    auto replacement=textures.LoadTexture("/watch",&sink,false);
    Check(replacement && replacement!=file);
    auto deferred=textures.LoadDeferredTexture("/later",&sink,false);
    Check(bool(deferred));
    events.Notify({"virt/later.bin",3,0});
    Check(sink.calls==2 && sink.last=="/later");
    sink.Reset();
    events.Notify({"virt/watch.bin",3,0});
    events.Notify({"virt/later.bin",3,0});
    Check(sink.calls==2);
    loader.Shutdown();
}
static Host host;
static CDiskWatchHost watch;
static LogSink logger;
static CD3DDeviceResources* manager;
static CD3DDevice::Texture files[17];
static void Start() {
    gal::Device::Create<Backend,Backend>(gal::DeviceContext(gal::DeviceContext::D3D9));
    gpg::GetLogBuffer()->AddTarget(&logger);
    D3DResourceCalls calls{};
    calls.watch=&watch;
    calls.resources=&host;
    if (!real) calls.read=[](const char* key) -> gpg::MemBuffer<const char> {
        if (!Read(key)) return {};
        return gpg::CopyMemBuffer(blob.data(),bytes);
    };
    calls.toVirtual=[](const char* key) { ResolvePath(key); return std::string{}; };
    auto resources=std::make_unique<CD3DDeviceResources>(std::move(calls));
    manager=resources.get();
    CD3DDevice::Get().SetResources(std::move(resources));
    manager->RegisterTextureFactories();
    Check(host.count==2);
    for (auto* f:host.factories) f->Init();
}
static void BeginFiles() { Check(!watch.Empty()); }
static void Stage(const char* key,U i) {
    auto* f=host.factories[i];
    auto pre=f->PreloadResource(key,f->mType);
    auto out=f->FinalizeResource(key,f->mType,pre,f->mPreloadType);
    if (pre) {
        auto& source=*static_cast<gpg::MemBuffer<const char>*>(pre.get());
        auto copy=source;
        Trace('C',copy.Size(),copy.mBegin==source.mBegin,copy.mData.use_count());
    }
    Trace('s',pre.use_count(),out.use_count());
}
static void Load(U i,U slot,const char* key,U flags=0,bool fallback=false) {
    observer.token=flags;
    auto* watcher=flags ? &observer : nullptr;
    auto& r=files[i];
    switch (slot) {
    case 0x28: r=manager->LoadTexture(key,watcher,fallback); break;
    case 0x2c: r=manager->LoadDeferredTexture(key,watcher,fallback); break;
    case 0x30: r=manager->LoadCachedTexture(key,watcher,fallback); break;
    case 0x38: r=manager->LoadUncachedTexture(key); break;
    case 0x3c: r=manager->LoadTextureBytes(key,blob.data(),bytes); break;
    default: std::abort();
    }
    Trace('l',i,bool(r),r.use_count());
}
static void Request(const char* key) { Trace('r',bool(manager->RequestTexture(key))); }
static void Ready(U i) { Trace('a',files[i]->IsReady()); }
static void Compare(U i,U j) { Trace('=',files[i]==files[j]); }
static void Dump() {
    gpg::MemBufferStream stream(4096);
    manager->DumpPreloadedTextures(stream);
    DumpText(stream.mWriteStart,stream.mWritePos);
}
static void Notify(const char* key,U action) { manager->Notify({key,action,45}); }
static void SetSkip(U n) { manager->SetSkipLevels(n); Trace('m',manager->GetSkipLevels()); }
static void DropFile(U i) { files[i].reset(); }
static void EndFiles() {
    for (auto& file:files) file.reset();
    host.held.reset();
    manager->ClearTextureCache();
    Dump();
}
static auto MountPack(const char* name) { return DISK_Mount(name); }
static void LoadPackFile(const char* name) {
    auto tex=manager->LoadUncachedTexture(name);
    Check(bool(tex));
    tex->GetTexture();
}
static void Stop() {
    CD3DDevice::Get().SetResources(nullptr);
    Check(watch.Empty() && host.count==0);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    sheets::Stop();
}
} // namespace pool
#include "pooltex_script.inc"
int main(int argc,char** argv) {
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return pool::Archives();
    pool::TestObservers();
    return pool::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
