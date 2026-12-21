#pragma once
#include "DiskWatchListener.h"
#include "ResourceClock.h"
#include "ResourceFactory.h"
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Moho {

struct ResourceSubscription;
class ResourceWatcher {
    friend class ResourceManager;
    std::vector<std::shared_ptr<ResourceSubscription>> mLinks;
public:
    ResourceWatcher() = default;
    ResourceWatcher(const ResourceWatcher&) = delete;
    ResourceWatcher& operator=(const ResourceWatcher&) = delete;
    virtual void OnChanged(const char* name) = 0;
    virtual ~ResourceWatcher();
    void Reset();                                                             // 0x4d7d40
};

struct ResourceSettings {
    std::atomic<bool> spewLoadSpam{false};
    std::atomic<bool> enablePrefetching{true};
    std::atomic<float> activityDelay{0.1f};
    std::atomic<int> afterPrefetchDelay{0};
    static ResourceSettings& Get();
};

struct ResourceHooks {
    std::function<std::string(const char*)> resolve;
    std::function<ResourceTime()> now=ResourceTime::Now;
    std::function<void(const char* name,int priority)> onWorkerStart;
    ResourceSettings* settings=nullptr;
    bool manual=false;
};

class ResourceManager final : public CDiskWatchListener, public ResourceFactoryHost {
public:
    explicit ResourceManager(CDiskWatchHost* watch=nullptr,ResourceHooks hooks={});
    ~ResourceManager() override;
    static ResourceManager& Get();                                            // 0x4d6170
    void Register(ResourceFactoryBase&) override;                              // 0x4d6570
    void Unregister(ResourceFactoryBase&) override;                            // 0x4d6640
    void Initialize();                                                        // 0x4d6720
    void Shutdown();                                                          // 0x4d6840
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override; // 0x4d6920
    std::shared_ptr<DeferredResource> Request(const char*,gpg::RType*) override;// 0x4d7270
    std::shared_ptr<void> Get(const std::shared_ptr<DeferredResource>&);       // 0x4d6d30

    // The same queue step drives the worker and hosts using a manual clock.
    enum class Step { Stopped, Disabled, Idle, Foreground, Delay, Skipped, Preloaded };
    Step Pump(ResourceTime& wake);
private:
    bool Matches(const SDiskWatchEvent&) const override { return true; }      // 0x4d6160
    void OnDiskEvent(const SDiskWatchEvent&) override;                         // 0x4d7ee0
    struct State;
    std::unique_ptr<State> mState;
};

} // namespace Moho
