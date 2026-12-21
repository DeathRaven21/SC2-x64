#include "ResourceManager.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "Path.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <limits>
#include <map>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>

namespace Moho {
namespace {
using Mutex=std::recursive_mutex;
using Lock=std::unique_lock<Mutex>;
using Object=std::shared_ptr<void>;
using Type=gpg::RType;
using Key=std::pair<std::string,Type*>;

int Compare(const char* a,const char* b) {
    // The classic-locale _stricmp path at 0xf0595d folds only A..Z.
    auto fold=[](unsigned char c) { return c>='A' && c<='Z' ? c+32 : int(c); };
    while (*a && fold(*a)==fold(*b)) { ++a; ++b; }
    return fold(*a)-fold(*b);
}
struct Before {
    bool operator()(const Key& a,const Key& b) const {
        int c=Compare(a.first.c_str(),b.first.c_str());
        return c<0 || (!c && std::less<Type*>{}(a.second,b.second));
    }
};

struct PrefetchData;
struct Record {
    explicit Record(const Key& key) : name(key.first),type(key.second) {}     // 0x4d5fd0
    std::string name;
    Type* type;
    bool loading=false,dirty=false;
    std::weak_ptr<void> object;
    bool failed=false;
    std::weak_ptr<PrefetchData> request;
    std::vector<std::weak_ptr<ResourceSubscription>> observers;
};

// Keep the record and its lock valid for handles surviving shutdown.
struct PrefetchData final : DeferredResource {
    using Entry=std::shared_ptr<Record>;
    PrefetchData(Entry entry,std::shared_ptr<Mutex> lock)
        : record(std::move(entry)),gate(std::move(lock)) {}
    Entry record;
    std::shared_ptr<Mutex> gate;
    Object preloaded,loaded;

    const char* GetName() const override { return record->name.c_str(); }
    Type* GetType() const override { return record->type; }
    bool IsReady() const override {                                           // 0x4d8590
        Lock lock(*gate);
        if (loaded || record->failed) return true;
        if (record->loading) return false;
        return preloaded || record->object.lock();
    }
};

std::string Resolve(const char* path) {
    auto* fs=DISK_GetFileSystem();
    return fs ? fs->Resolve(path,nullptr) : std::string{};
}

int DelayNanos(ResourceTime last,float delay) {
    auto limit=float(last.nanos)+delay*1.0e9f;
    return limit>=-0x1p31f && limit<0x1p31f ? int(limit) : (std::numeric_limits<int>::min)();
}
} // namespace

struct ResourceSubscription {
    ResourceSubscription(const char* path,ResourceWatcher* owner,std::shared_ptr<Mutex> mutex)
        : name(path),observer(owner),gate(std::move(mutex)) {}                // 0x4d5f50
    std::string name;
    ResourceWatcher* observer;
    std::shared_ptr<Mutex> gate;
};

ResourceWatcher::~ResourceWatcher() { Reset(); }
void ResourceWatcher::Reset() {
    for (auto& link:mLinks) {
        Lock guard(*link->gate);
        link->observer=nullptr;
    }
    mLinks.clear();
}

ResourceSettings& ResourceSettings::Get() {
    static ResourceSettings settings;
    return settings;
}

struct ResourceManager::State {
    explicit State(ResourceHooks calls)
        : hooks(std::move(calls)),settings(hooks.settings ? *hooks.settings : ResourceSettings::Get()),
          last(hooks.now()) {
        if (!hooks.resolve) hooks.resolve=Resolve;
    }
    ResourceHooks hooks;
    ResourceSettings& settings;
    std::shared_ptr<Mutex> gate=std::make_shared<Mutex>();
    std::vector<ResourceFactoryBase*> pending;
    std::map<Type*,ResourceFactoryBase*> factories;
    bool initialized=false;
    unsigned activeLoads=0;
    ResourceTime last;
    std::map<Key,std::shared_ptr<Record>,Before> records;
    std::deque<std::weak_ptr<PrefetchData>> queue;
    std::condition_variable_any work,loaded;
    std::thread worker;

    std::shared_ptr<Record> Find(const char* path,Type* type,bool prefetch) {
        if (!path) return {};
        std::string name;
        if (*path && (*path!='/' || path[1]=='/')) name=path;
        else if (prefetch || PATH_IsVirtual(path)) name=hooks.resolve(path);
        if (name.empty()) return {};
        Key key{std::move(name),type};
        auto it=records.find(key);
        if (it!=records.end()) return it->second;
        auto record=std::make_shared<Record>(key);
        records.emplace(std::move(key),record);
        return record;
    }

    ResourceFactoryBase* Factory(Type* type) const {                           // 0x4d7d20
        auto it=factories.find(type);
        return it==factories.end() ? nullptr : it->second;
    }

    Object Load(Record& entry,Lock& lock) {                                    // 0x4d6dc0
        auto request=entry.request.lock();
        while (entry.loading) loaded.wait(lock);
        auto result=entry.object.lock();
        if (result || entry.failed) return result;
        auto* factory=Factory(entry.type);
        if (!factory) return {};
        entry.loading=true;
        ++activeLoads;
        auto finish=[&] {
            entry.loading=false;
            --activeLoads;
            last=hooks.now();
            loaded.notify_all();
        };
        try {
            do {
                entry.dirty=false;
                auto data=request ? request->preloaded : Object{};
                lock.unlock();
                if (data) {
                    result=factory->FinalizeResource(entry.name.c_str(),entry.type,
                                                       std::move(data),factory->mPreloadType);
                } else result=factory->LoadResource(entry.name.c_str(),entry.type);
                lock.lock();
                if (request) {
                    request->preloaded.reset();
                    request->loaded=result;
                }
            } while (entry.dirty);
        } catch (...) {
            if (!lock.owns_lock()) lock.lock();
            finish();
            throw;
        }
        entry.object=result;
        entry.failed=!result;
        finish();
        return result;
    }

    Step Advance(Lock& lock,ResourceTime& wake) {                              // 0x4d7770
        if (!initialized) return Step::Stopped;
        if (!settings.enablePrefetching) {
            wake=hooks.now();
            wake.seconds+=10;
            return Step::Disabled;
        }
        if (queue.empty()) return Step::Idle;
        if (activeLoads) return Step::Foreground;
        auto now=hooks.now();
        wake={last.seconds,DelayNanos(last,settings.activityDelay)};
        // The activity check compares seconds first, without carrying the
        // nanoseconds into the next second. The post-load sleep does carry.
        if (now.seconds<wake.seconds || (now.seconds==wake.seconds &&
                int32_t(uint32_t(now.nanos)-uint32_t(wake.nanos))<0)) return Step::Delay;

        auto request=queue.front().lock();
        queue.pop_front();
        if (!request) return Step::Skipped;
        auto& entry=*request->record;
        if (entry.loading || entry.failed) return Step::Skipped;
        request->loaded=entry.object.lock();
        if (request->loaded) return Step::Skipped;
        auto* factory=Factory(entry.type);
        if (!factory) return Step::Skipped;
        entry.loading=true;
        lock.unlock();
        Object data;
        try { data=factory->PreloadResource(entry.name.c_str(),factory->mPreloadType); }
        catch (...) {
            // A failed background read can still use the foreground loader.
        }
        lock.lock();
        request->preloaded=std::move(data);
        if (entry.dirty) {
            entry.dirty=false;
            queue.emplace_front(request);
        }
        loaded.notify_all();
        entry.loading=false;
        wake=hooks.now();
        wake.nanos=int32_t(uint32_t(wake.nanos)+uint32_t(settings.afterPrefetchDelay)*1000000u);
        if (wake.nanos>=1000000000) {
            wake.seconds+=wake.nanos/1000000000;
            wake.nanos%=1000000000;
        }
        return Step::Preloaded;
    }

    void Run() {
        if (hooks.onWorkerStart) hooks.onWorkerStart("Prefetcher thread.",-15);
        Lock lock(*gate);
        for (;;) {
            ResourceTime wake{};
            switch (Advance(lock,wake)) {
            case Step::Stopped: return;
            case Step::Idle: work.wait(lock); break;
            case Step::Foreground: loaded.wait(lock); break;
            case Step::Skipped: break;
            default: {
                auto delay=gpg::calendar::Subtract(wake.ToUTC(),hooks.now().ToUTC());
                if (delay>0)
                    work.wait_for(lock,std::chrono::microseconds(delay),[&]{ return !initialized; });
                break;
            }
            }
        }
    }
};

ResourceManager& ResourceManager::Get() {
    static ResourceManager manager(&CDiskWatchService::Instance().Host());
    return manager;
}
ResourceManager::ResourceManager(CDiskWatchHost* watch,ResourceHooks hooks)
    : CDiskWatchListener(watch,"*"),mState(std::make_unique<State>(std::move(hooks))) {}
ResourceManager::~ResourceManager() { Shutdown(); }

void ResourceManager::Register(ResourceFactoryBase& factory) {
    auto& s=*mState;
    Lock guard(*s.gate);
    if (!s.initialized) s.pending.push_back(&factory);
    else s.factories.emplace(factory.mType,&factory);
}

void ResourceManager::Unregister(ResourceFactoryBase& factory) {
    auto& s=*mState;
    Lock guard(*s.gate);
    s.factories.erase(factory.mType);
    auto p=std::find(s.pending.begin(),s.pending.end(),&factory);
    if (p!=s.pending.end()) s.pending.erase(p);
}

void ResourceManager::Initialize() {
    auto& s=*mState;
    Lock guard(*s.gate);
    s.initialized=true;
    for (auto* factory:s.pending) {
        factory->Init();
        s.factories.emplace(factory->mType,factory);
    }
    s.pending.clear();
}

void ResourceManager::Shutdown() {
    auto& s=*mState;
    Lock lock(*s.gate);
    s.initialized=false;
    if (s.worker.joinable()) {
        s.work.notify_all();
        s.loaded.notify_all();
        lock.unlock();
        s.worker.join();
    }
}

std::shared_ptr<void> ResourceManager::Get(const char* path,ResourceWatcher* watcher,Type* type) {
    auto& s=*mState;
    Lock lock(*s.gate);
    auto entry=s.Find(path,type,false);
    if (!entry) return {};
    if (watcher) {
        auto& links=entry->observers;
        bool duplicate=false;
        for (auto i=links.begin();i!=links.end();) {
            if (auto link=i->lock()) {
                if (link->observer==watcher) duplicate=true;
                ++i;
            } else i=links.erase(i);
        }
        if (!duplicate) {
            auto link=std::make_shared<ResourceSubscription>(path,watcher,s.gate);
            watcher->mLinks.push_back(link);
            links.emplace_back(link);
        }
    }
    return s.Load(*entry,lock);
}

std::shared_ptr<void> ResourceManager::Get(const std::shared_ptr<DeferredResource>& value) {
    auto request=std::dynamic_pointer_cast<PrefetchData>(value);
    if (!request || request->gate!=mState->gate) return {};
    Lock lock(*mState->gate);
    return mState->Load(*request->record,lock);
}

std::shared_ptr<DeferredResource> ResourceManager::Request(const char* path,Type* type) {
    auto& s=*mState;
    Lock lock(*s.gate);
    auto entry=s.Find(path,type,true);
    if (!entry) return {};
    if (auto existing=entry->request.lock()) return existing;
    auto request=std::make_shared<PrefetchData>(entry,s.gate);
    entry->request=request;
    if (!entry->object.lock()) {
        s.queue.emplace_back(request);
        if (s.worker.joinable()) s.work.notify_all();
        else if (!s.hooks.manual) s.worker=std::thread(&State::Run,&s);
    }
    return request;
}

ResourceManager::Step ResourceManager::Pump(ResourceTime& wake) {
    auto& s=*mState;
    if (!s.hooks.manual) throw std::logic_error("resource worker is not manual");
    Lock lock(*s.gate);
    return s.Advance(lock,wake);
}

void ResourceManager::OnDiskEvent(const SDiskWatchEvent& event) {
    auto& s=*mState;
    Lock lock(*s.gate);
    std::vector<std::shared_ptr<ResourceSubscription>> callbacks;
    auto i=s.records.lower_bound({event.path,nullptr});
    while (i!=s.records.end() && !Compare(i->first.first.c_str(),event.path.c_str())) {
        auto& entry=*i++->second;
        if (entry.loading) entry.dirty=true;
        entry.object.reset();
        entry.failed=false;
        if (auto request=entry.request.lock()) {
            request->preloaded.reset();
            request->loaded.reset();
        }
        for (const auto& link:entry.observers)
            if (auto live=link.lock()) callbacks.push_back(std::move(live));
    }
    for (auto& link:callbacks)
        if (link->observer) link->observer->OnChanged(link->name.c_str());
}
} // namespace Moho
