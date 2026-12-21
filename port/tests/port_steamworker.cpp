#include "../src/moho/NetSteamWorker.h"
#include "gpg/Time.h"
#include "steamworker_fixture.h"
#include <utility>

namespace worker {
using namespace Moho;
using Work=SteamWorkerHost::Work;
static Work service;
static std::vector<Work> failures;
static std::weak_ptr<INetConnector> weak;
static CNetSteamConnector* connector;
static SteamSessionCallback* callbacks[2]{};

struct Host final : SteamWorkerHost {
    void Register(SteamSessionCallback& cb) override {
        callbacks[cb.Id()-1202]=&cb;
        Registered(cb.Id(),cb.Size());
    }
    void Unregister(SteamSessionCallback& cb) noexcept override {
        VerifyWorker(callbacks[cb.Id()-1202]==&cb);
        callbacks[cb.Id()-1202]=nullptr;
        Removed(cb.Id());
    }
    void CreateSignal() override { std::putchar('e'); }
    int64_t Ticks() const override { return int64_t(ticks); }
    int64_t FileTime() override { return int64_t(epoch*10+7); }
    void Launch(Work fn) override {
        VerifyWorker(!service);
        service=std::move(fn);
    }
    void SetupWorker(const char* name,int level) override { Priority(name,level); }
    void RunCallbacks() override { OnCallbacks(); }
    void Wait(unsigned ms) override { OnWait(ms); }
    void Reset() override { std::putchar('r'); }
    void AcceptSession(Q id) override { Accepted(id); }
    void Post(Work fn) override { failures.push_back(std::move(fn)); Posted(); }
    bool Endpoint(Q,SteamEndpoint&) override { return false; }
    void Wake() override { ++wakes; }
    bool Submit(Q id,const char* data,U n) override { return Transmit(id,data,n); }
    bool Available(U& n) override { return worker::Available(n); }
    bool Read(Q& id,char* dst,U cap,U& n) override { return GetPacket(id,dst,cap,n); }
    void Notify(void* h) override { VerifyWorker(uintptr_t(h)==appEvent); ++notices; }
};
static void Create() {
    gpg::time::gFrequency=1000000;
    gpg::time::gSecondsPerTick=1.e-6f;
    SteamSettings s;
    s.compression=int(test&1);
    connector=CNetSteamConnector::Create(std::make_shared<Host>(),s);
    weak=connector->Self();
    VerifyWorker(weak.lock().get()==connector && service);
    connector->SetEvent(reinterpret_cast<void*>(appEvent));
}
static void Session(bool failure,Q id,uint8_t code,bool extended) {
    unsigned char record[9];
    std::memcpy(record,&id,8);
    record[8]=code;
    auto cb=callbacks[failure];
    VerifyWorker(cb);
    if (extended) cb->Run(record,false,0x1234567890ULL);
    else cb->Run(record);
}
static void Connect(Q id) { VerifyWorker(connector->Connect(id)); }
static void Release() { connector->Release(); }
static void Poll() { connector->Poll(); }
static void RunWorker() { service(); }
static void DrainFailures() {
    auto pending=std::move(failures);
    failures.clear();
    for (auto& task:pending) task();
}
static void Dispose() {
    service={};
    connector=nullptr;
    VerifyWorker(weak.expired());
    weak.reset();
}
} // namespace worker
#include "steamworker_script.inc"
#include "steamworker_native.h"
int main(int argc,char** argv) {
    int rc=worker::Run(argc,argv);
    worker::CheckConcurrent(worker::test>512 ? 128 : 16);
    return rc;
}
