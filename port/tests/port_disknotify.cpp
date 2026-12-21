#include "../src/plat/DiskWatchWin.h"
#include "gpg/Time.h"
#include "disknotify_fixture.h"

using namespace Moho;
using namespace notify_test;

static const disk::WatchApi api{Open,Probe,Start,Result,Last,Cancel,Close};
static std::unique_ptr<DiskWatchSource> OpenSource(const char* path) {
    return disk::OpenDirectory(path,api);
}
static bool Available(const char* path) { return disk::FileAvailable(path,api); }
static std::unique_ptr<CDiskWatchService> service;
static std::unique_ptr<CDiskWatchListener> listeners[4];
static void Attach(U id);
struct Listener final : CDiskWatchListener {
    U id;
    Listener(CDiskWatchHost& host,U index)
        : CDiskWatchListener(&host,index==2?"*.dds;*.hlsl":"*"),id(index) {}
    void OnDiskEvent(const SDiskWatchEvent& event) override {
        notify_test::Notify(id,event.path.c_str(),event.action,event.value);
        if (mutate && !id) {
            mutate=false;
            listeners[1].reset();
            Attach(3);
        }
        if (id==2) CDiskWatchListener::OnDiskEvent(event);
    }
};
static void Attach(U id) { listeners[id]=std::make_unique<Listener>(service->Host(),id); }
static void Setup() {
    DiskWatchCalls calls{OpenSource,Available,Invalidate,Log,Ticks,nullptr,Policy};
    service=std::make_unique<CDiskWatchService>(calls);
    for (U i=0;i<3;++i) Attach(i);
}
static void Finish() {
    auto events=listeners[2]->TakeEvents();
    auto copy=events;
    events.clear();
    for (const auto& event:copy)
        Notify(4,event.path.c_str(),event.action,event.value);
    for (auto& listener:listeners) listener.reset();
    Require(service->Host().Empty());
    service.reset();
}
static bool Permissions() { return CDiskWatchService::CheckAccess(Policy); }
static bool Add(const char* path) { return service->Add(path); }
static bool Remove(const char* path) { return service->Remove(path); }
static void Poll() { service->Poll(); }
static double Elapsed(int64_t start) { return service->MillisecondsSince(start); }

// Out-of-range OS record sizes are native-only guard cases. The x86 parser
// disregards the byte count and cannot safely consume these responses.
struct ShortRead final : DiskWatchSource {
    uint32_t* data=nullptr;
    unsigned i=0;
    bool Start(void* out,uint32_t size) override {
        Require(size==4096);
        data=static_cast<uint32_t*>(out);
        return true;
    }
    Result Check(uint32_t& bytes) override {
        constexpr uint32_t sizes[]{0,4097,11,12,4096};
        if (i==5) return Result::Pending;
        data[0]=0;
        data[1]=1;
        data[2]=UINT32_MAX;
        bytes=sizes[i++];
        return Result::Changed;
    }
    void Cancel() override { Require(i==5); }
};
static void GuardCases() {
    DiskWatchCalls calls{};
    calls.open=[](const char*) -> std::unique_ptr<DiskWatchSource> {
        return std::make_unique<ShortRead>();
    };
    calls.ticks=[]() -> int64_t { std::abort(); };
    CDiskWatchService host(calls);
    Require(!host.Add(nullptr) && !host.Remove(nullptr));
    Require(host.Add("short"));
    host.Poll();
    Require(host.Remove("short"));
}

#include "disknotify_script.inc"
int main(int argc,char** argv) {
    GuardCases();
    gpg::time::gFrequency=1024;
    gpg::time::gSecondsPerTick=1.f/1024.f;
    return Exercise(argc>1?std::atoi(argv[1]):128);
}
