#include "AsyncThreadedNetworkCall.h"
#include "gpg/Win32.h"
#include <chrono>
#include <thread>
#include <utility>

namespace Moho {
namespace {
class NetworkWorker final : public AsyncThreadedNetworkCall::Worker {
    std::thread mThread;
public:
    explicit NetworkWorker(std::function<void()> fn):mThread(std::move(fn)) {}
    ~NetworkWorker() override { Join(); }
    void Join() override { if (mThread.joinable()) mThread.join(); }
};
}

AsyncThreadedNetworkCall::AsyncThreadedNetworkCall(Services services)
    :mServices(std::move(services)) {}
AsyncThreadedNetworkCall::~AsyncThreadedNetworkCall() {
    mActive=false;
    mWorker.reset();
}
void AsyncThreadedNetworkCall::SetThreadName(const char* name) const {
    if (mServices.name) mServices.name(name);
    else gpg::NameCurrentThread(name);
}
void AsyncThreadedNetworkCall::NameThread() {
    SetThreadName("AsyncThreadedNetworkCall");
}
void AsyncThreadedNetworkCall::SleepFor(unsigned milliseconds) const {
    if (mServices.sleep) mServices.sleep(milliseconds);
    else std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

void AsyncThreadedNetworkCall::Start() {
    std::lock_guard lock(mMutex);
    mActive=true;
    mStatus=Status::Running;
    auto run=[this] { Run(); };
    if (mServices.launch) mWorker=mServices.launch(run);
    else mWorker=std::make_unique<NetworkWorker>(run);
}
void AsyncThreadedNetworkCall::Wait() {
    std::unique_lock lock(mMutex);
    while (mActive) {
        lock.unlock();
        SleepFor(10);
        lock.lock();
    }
}
void AsyncThreadedNetworkCall::Stop() {
    std::unique_lock lock(mMutex);
    if (!mActive) return;
    mActive=false;
    auto worker=std::move(mWorker);
    lock.unlock();
    if (worker) worker->Join();
    worker.reset();
    lock.lock();
    Cancelled();
    mStatus=Status::Idle;
}

void AsyncThreadedNetworkCall::Run() {
    std::unique_lock lock(mMutex);
    NameThread();
    mStatus=Status::Running;
    lock.unlock();
    Execute();
    while (mStatus==Status::Running) {
        SleepFor(mInterval);
        if (!mActive) return;
        Poll();
    }
    lock.lock();
    if (mStatus==Status::Complete) Completed();
    mActive=false;
}
} // namespace Moho
