#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

namespace Moho {

// A provider starts its request, then pumps it until a callback marks the
// request failed or complete. Cancellation and completion are distinct.
class AsyncThreadedNetworkCall {
public:
    enum class Status : unsigned { Idle, Running, Failed, Complete };
    struct Worker {
        virtual ~Worker()=default;
        virtual void Join()=0;
    };
    struct Services {
        std::function<std::unique_ptr<Worker>(std::function<void()>)> launch;
        std::function<void(unsigned)> sleep;
        std::function<void(const char*)> name;
    };
    explicit AsyncThreadedNetworkCall(Services={});                            // 0xae4970
    // Derived owners stop before their own callback state is released.
    virtual ~AsyncThreadedNetworkCall();                                       // 0xae49a0
    void Start();                                                             // 0xae4600
    void Wait();                                                              // 0xae46c0
    void Stop();                                                              // 0xae47b0
    Status Current() const { return mStatus; }
    bool Active() const { return mActive; }
protected:
    virtual void Execute()=0;
    virtual void Poll() {}                                                    // 0xae49e0
    virtual void Cancelled() {}                                               // 0xae49f0
    virtual void Completed() {}                                               // 0xae4a00
    virtual void NameThread();                                                // 0xae4a10
    void SetThreadName(const char* name) const;
    mutable std::recursive_mutex mMutex;
    unsigned mInterval=10;
    std::atomic<Status> mStatus{Status::Idle};
private:
    void Run();                                                               // 0xae4880
    void SleepFor(unsigned milliseconds) const;
    Services mServices;
    std::unique_ptr<Worker> mWorker;
    std::atomic<bool> mActive{false};
};
} // namespace Moho
