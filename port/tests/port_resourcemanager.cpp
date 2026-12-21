#include "../src/moho/ResourceManager.h"
#include "../src/moho/PrefetchSet.h"
#include "resource_trace.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace restest {
using namespace Moho;
using Object=std::shared_ptr<void>;
using Type=gpg::RType*;
static CDiskWatchHost watch;
static ResourceSettings settings;
static std::unique_ptr<ResourceManager> host;
static void Notify(const char* name) { watch.Notify({name,3,0}); }
static void SetClock(uint64_t m) { millis=m; }
static Type Marker(U id) { return reinterpret_cast<Type>(uintptr_t(id)); }

struct Value {
    Object ptr;
    void Reset() { ptr.reset(); }
    unsigned Id() const { return ptr ? static_cast<Item*>(ptr.get())->id : 0; }
};
struct Factory : ResourceFactoryBase {
    U id;
    explicit Factory(U n) : id(n) {}
    void Init() override {
        std::printf(" I%u",id);
        mType=Marker(id);
        mPreloadType=Marker(id+100);
    }
    Object Call(char kind,const char* path,Type type,unsigned data=0) {
        if (!Invoke(kind,id,path,U(uintptr_t(type)),data)) return {};
        return std::make_shared<Item>();
    }
    Object LoadResource(const char* path,Type type) override { return Call('L',path,type); }
    Object PreloadResource(const char* path,Type type) override { return Call('P',path,type); }
    Object FinalizeResource(const char* path,Type type,Object data,Type pre) override {
        Check(pre==mPreloadType);
        return Call('F',path,type,static_cast<Item*>(data.get())->id);
    }
    void Bind() { host->Register(*this); }
    void Unbind() { host->Unregister(*this); }
};
struct Watch : ResourceWatcher {
    unsigned id;
    Watch* detach=nullptr;
    explicit Watch(unsigned n) : id(n) {}
    void OnChanged(const char* path) override {
        std::printf(" W%u:%s",id,path);
        if (detach) detach->Reset();
    }
};
static void Read(Value& out,const char* path,U type,Watch* watcher=nullptr) {
    out.Reset();
    out.ptr=host->Get(path,watcher,Marker(type));
    std::printf(" =%u",out.Id());
}
struct Ticket {
    std::shared_ptr<DeferredResource> ptr;
    void Reset() { ptr.reset(); }
    void Queue(const char* path,U type) { Reset(); ptr=host->Request(path,Marker(type)); }
    void Report() {
        PrefetchHandleBase handle{ptr};
        if (!ptr) std::printf(" -%d",handle.IsReady());
        else std::printf(" T%u:%s:%d",U(uintptr_t(handle.GetType())),handle.GetName(),handle.IsReady());
    }
    bool Same(Ticket& rhs) { return ptr==rhs.ptr; }
    void Finish(Value& out) {
        out.Reset();
        out.ptr=host->Get(ptr);
        std::printf(" =%u",out.Id());
    }
};
static void Settings(bool enabled,float delay,int after) {
    settings.enablePrefetching=enabled;
    settings.activityDelay=delay;
    settings.afterPrefetchDelay=after;
}
static void Step() {
    using S=ResourceManager::Step;
    ResourceTime wake{};
    S step;
    do { step=host->Pump(wake); } while (step==S::Skipped);
    if (step==S::Idle) std::printf(" I");
    else if (step==S::Foreground) std::printf(" A");
    else std::printf(" S%lld",static_cast<long long>(wake.ToUTC()));
}
static void Start() {
    ResourceHooks hooks;
    hooks.manual=true;
    hooks.settings=&settings;
    hooks.resolve=Resolve;
    hooks.now=[] { return ResourceTime{int64_t(millis/1000),int32_t(millis%1000)*1000000}; };
    host=std::make_unique<ResourceManager>(&watch,hooks);
    Check(!watch.Empty());
}
static void Init() { host->Initialize(); }
static void Stop() { host->Shutdown(); }
static void End() { host.reset(); Check(watch.Empty()); }

#include "resource_script.inc"

// The native worker uses real synchronization with a memory-only producer.
// Hold preload until the foreground thread exists, then verify the result
// survives shutdown and that two callers observe the same final object.
static void NativeWorker() {
    struct Test : ResourceFactoryBase {
        std::condition_variable cv;
        std::mutex gate;
        bool entered=false,proceed=false;
        std::atomic<int> finalized{0};
        void Init() override { mType=Marker(1); mPreloadType=Marker(2); }
        Object LoadResource(const char*,Type) override { std::abort(); }
        Object PreloadResource(const char*,Type type) override {
            Check(type==mPreloadType);
            std::unique_lock<std::mutex> lock(gate);
            entered=true;
            cv.notify_all();
            Check(cv.wait_for(lock,std::chrono::seconds(5),[&]{ return proceed; }));
            return std::make_shared<int>(123);
        }
        Object FinalizeResource(const char*,Type type,Object data,Type pre) override {
            Check(type==mType && pre==mPreloadType);
            ++finalized;
            return data;
        }
    } factory;
    ResourceSettings options;
    options.activityDelay=0;
    ResourceHooks hooks;
    hooks.settings=&options;
    hooks.onWorkerStart=[](const char* label,int priority) {
        Check(!std::strcmp(label,"Prefetcher thread.") && priority==-15);
    };
    std::shared_ptr<DeferredResource> request;
    {
        ResourceManager manager(nullptr,hooks);
        manager.Register(factory);
        manager.Initialize();
        Check(!manager.Get(nullptr,nullptr,Marker(1)));
        Check(!manager.Request(nullptr,Marker(1)));
        Check(!manager.Get("no factory",nullptr,Marker(3)));
        request=manager.Request("memory",Marker(1));
        std::unique_lock<std::mutex> lock(factory.gate);
        Check(factory.cv.wait_for(lock,std::chrono::seconds(5),[&]{return factory.entered;}));
        Check(!request->IsReady());
        Object other;
        std::thread read([&]{ other=manager.Get("MEMORY",nullptr,Marker(1)); });
        factory.proceed=true;
        factory.cv.notify_all();
        lock.unlock();
        auto local=manager.Get(request);
        read.join();
        Check(local && local==other && *static_cast<int*>(local.get())==123);
        Check(factory.finalized==1 && request->IsReady());
        manager.Shutdown();
        manager.Unregister(factory);
    }
    Check(request->IsReady() && !std::strcmp(request->GetName(),"memory"));
}
static void NativeFailures() {
    struct Test : ResourceFactoryBase {
        unsigned calls=0;
        void Init() override { mType=Marker(1); mPreloadType=Marker(2); }
        Object LoadResource(const char*,Type) override {
            if (!calls++) throw 42;
            return std::make_shared<int>(77);
        }
        Object PreloadResource(const char*,Type) override { throw 43; }
        Object FinalizeResource(const char*,Type,Object,Type) override { std::abort(); }
    } factory;
    ResourceHooks hooks;
    hooks.manual=true;
    ResourceSettings options;
    options.activityDelay=0;
    hooks.settings=&options;
    hooks.now=[] { return ResourceTime{1,0}; };
    ResourceManager manager(nullptr,hooks);
    manager.Register(factory);
    manager.Initialize();
    auto request=manager.Request("retry",Marker(1));
    ResourceTime deadline{};
    Check(manager.Pump(deadline)==ResourceManager::Step::Preloaded && !request->IsReady());
    try { manager.Get(request); std::abort(); }
    catch (int code) { Check(code==42); }
    auto object=manager.Get(request);
    Check(object && *static_cast<int*>(object.get())==77 && request->IsReady());
    manager.Unregister(factory);
}
} // namespace restest

int main(int argc,char** argv) {
    restest::NativeWorker();
    restest::NativeFailures();
    return restest::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
