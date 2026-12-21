#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <stdexcept>
#include <thread>

namespace worker {
// In addition to the deterministic x86 comparison, exercise the producer and
// application threads concurrently. A synthetic answer drives a real receive
// callback. No Steam client or OS network operations are used.
struct ThreadHost final : SteamWorkerHost {
    using Clock=std::chrono::steady_clock;
    std::mutex mutex;
    std::condition_variable changed;
    std::atomic<int64_t> clock{int64_t(start)};
    std::thread thread;
    SteamSessionCallback* failure=nullptr;
    Work late;
    Q remote=0;
    bool wake=false,notified=false,finished=false,answer=false;
    unsigned added=0,dropped=0,sends=0,failStep=0;
    void Register(SteamSessionCallback& cb) override {
        if (cb.Id()==1203) {
            if (failStep==1) throw std::runtime_error("registration");
            failure=&cb;
        }
        ++added;
    }
    void Unregister(SteamSessionCallback& cb) noexcept override {
        if (cb.Id()==1203) failure=nullptr;
        ++dropped;
    }
    void CreateSignal() override {
        if (failStep==2) throw std::runtime_error("signal");
    }
    void Launch(Work fn) override {
        if (failStep==3) throw std::runtime_error("launch");
        thread=std::thread([this,fn=std::move(fn)]() mutable {
            fn();
            fn={};
            std::lock_guard<std::mutex> guard(mutex);
            finished=true;
            changed.notify_all();
        });
    }
    void SetupWorker(const char*,int) override {}
    void RunCallbacks() override {
        if (failure && !late) {
            unsigned char record[9]{};
            record[8]=2;
            failure->Run(record);
        }
    }
    void Post(Work fn) override { late=std::move(fn); }
    void AcceptSession(Q) override { std::abort(); }
    int64_t FileTime() override { return int64_t(epoch*10); }
    int64_t Ticks() const override { return clock.load(); }
    bool Endpoint(Q,SteamEndpoint&) override { return false; }
    void Wake() override {
        std::lock_guard<std::mutex> guard(mutex);
        wake=true;
        changed.notify_all();
    }
    void Wait(unsigned delay) override {
        std::unique_lock<std::mutex> lock(mutex);
        changed.wait_for(lock,std::chrono::milliseconds(delay),[&]{return wake;});
        clock+=2000;
    }
    void Reset() override {
        std::lock_guard<std::mutex> guard(mutex);
        wake=false;
    }
    bool Submit(Q id,const char* p,U size) override {
        VerifyWorker(id && size>=15);
        ++sends;
        if (!p[0]) {
            remote=id;
            answer=true;
        }
        return true;
    }
    bool Available(U& n) override { n=92; return answer; }
    bool Read(Q& id,char* dst,U cap,U& n) override {
        VerifyWorker(answer && cap>=92);
        answer=false;
        id=remote;
        n=92;
        std::memset(dst,0,92);
        dst[0]=1;
        dst[5]=2;
        dst[7]=1;
        dst[13]=77;
        dst[15]=14;
        std::memcpy(dst+19,&epoch,8);
        return true;
    }
    void Notify(void* h) override {
        VerifyWorker(uintptr_t(h)==appEvent);
        std::lock_guard<std::mutex> lock(mutex);
        notified=true;
        changed.notify_all();
    }
    void Await(bool& flag) {
        std::unique_lock<std::mutex> lock(mutex);
        VerifyWorker(changed.wait_until(lock,Clock::now()+std::chrono::seconds(5),[&]{return flag;}));
    }
};
struct ReentrantReceiver final : IMessageReceiver {
    INetConnector* owner;
    INetConnection* peer;
    unsigned opened=0,closed=0;
    void Receive(CMessage& msg,CMessageDispatcher&) override {
        if (msg.Type()==0x6f) {
            ++opened;
            owner->Poll();
            peer->Send(CMessage(0x45));
            owner->Dispatch();
            owner->Release();
        } else if (msg.Type()==0x71) {
            ++closed;
            owner->Release();
        } else std::abort();
    }
};
static void CheckConcurrent(unsigned iterations) {
    for (unsigned fail=1;fail<=3;++fail) {
        auto host=std::make_shared<ThreadHost>();
        host->failStep=fail;
        try {
            CNetSteamConnector::Create(host);
            std::abort();
        } catch (const std::runtime_error&) {
            VerifyWorker(!host->failure && host->added==host->dropped && host.use_count()==1);
        }
    }
    for (unsigned i=0;i<iterations;++i) {
        auto host=std::make_shared<ThreadHost>();
        ReentrantReceiver receiver;
        SteamSettings settings;
        settings.compression=i%2;
        auto* c=CNetSteamConnector::Create(host,settings);
        auto handle=c->Self();
        auto owner=handle.lock();
        VerifyWorker(owner.get()==c);
        c->SetEvent(reinterpret_cast<void*>(appEvent));
        receiver.owner=c;
        receiver.peer=c->Connect(0x7654321000000001ULL+i);
        receiver.peer->Register(0,256,receiver);
        host->Await(host->notified);
        c->Poll();
        VerifyWorker(receiver.opened==1 && receiver.closed==1);
        host->Await(host->finished);
        host->thread.join();
        VerifyWorker(host->added==2 && host->dropped==2 && host->sends>=3 && host->late);
        owner.reset();
        VerifyWorker(handle.expired());
        host->late();
    }
    std::fprintf(stderr,"concurrent shutdowns=%u\n",iterations);
}
} // namespace worker
