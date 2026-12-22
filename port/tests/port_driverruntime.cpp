#include "driverruntime_fixture.h"
#include "driver_app.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/SimDriverConsole.h"
#include "../src/moho/SimDriverRuntime.h"
#include "gpg/Log.h"
#include <atomic>
#include <stdexcept>
#include <thread>

namespace driverruntime {
using namespace Moho;
struct Native final : Script, drivertest::App, gpg::LogTarget {
    EntityDB entities;
    // Empty publishers are borrowed by each synthetic SimBoot. They have
    // no command owners and must not keep a Sim pointer past shutdown.
    CCommandDB commands{nullptr};
    CResearchCmdDB research{nullptr};
    int wake=0,frame=0;
    std::atomic<bool> frameReady{false};
    struct Host final : SimWorkerHost {
        Native& test;
        Host(Native& d,const CommandLine& args) : SimWorkerHost(d,args),test(d) {}
        void NameThread(const char* name) override {
            Check(!std::strcmp(name,"Sim") || !std::strcmp(name,"Issue"));
        }
        void SetPriority(int priority) override { Check(priority==2); }
        void* CreateSignal(bool manual) override {
            Check(test.events++==unsigned(manual));
            return manual?&test.frame:&test.wake;
        }
        void SetSignal(void* event,bool active) override {
            if (event==&test.frame) test.frameReady=active;
            else Check(event==&test.wake && active);
        }
        void CloseSignal(void* event) noexcept override {
            Check(event==(test.closed++ ? &test.frame:&test.wake));
        }
        void WaitSignal(void* event,unsigned ms) override {
            Check(event==&test.wake && ms==10);
            std::this_thread::yield();
        }
        std::unique_ptr<SimWorker> Launch(Work fn) override {
            ++test.launched;
            return SimWorkerHost::Launch(std::move(fn));
        }
    };
    struct Clients final : CClientManagerImpl {
        Native& test;
        Clients(Native& d) : CClientManagerImpl(1,1,false),test(d) {}
        ~Clients() override {
            Check(!Receiver(0) && !Receiver(49));
            ++test.clientsGone;
        }
        void SetEvent(void* event) override {
            if (event) Check(event==&test.wake);
            else ++test.detached;
        }
        void Broadcast(const CMessage& m) override {
            if (m.Type()==3) return;
            Check(m.Type()==1 && m.Size()==4);
            test.source=static_cast<unsigned char>(*m.Payload());
        }
        void Poll() override {}
        void SetSpeedLimit(int) override {}
        ClientBeat AvailableBeat() const override { return test.Count(); }
        void DispatchBeat(ClientBeat beat) override {
            Check(beat==++test.steps && Receiver(0) && Receiver(0)==Receiver(49) && !Receiver(50));
            if (test.FailStep()) throw std::runtime_error("fixture");
        }
    };
    struct ReplayStream final : gpg::Stream {
        Script& test;
        explicit ReplayStream(Script& s) : test(s) {}
        ~ReplayStream() override { ++test.release; }
    };
    struct Request final : ISimSaveRequest {
        Script& test;
        explicit Request(Script& d) : test(d) {}
        ~Request() { ++test.requests; }
        gpg::WriteArchive& Writer() override { std::abort(); }
        void Complete(const SimSaveResult&) override { std::abort(); }
    };
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        if (text.find("Sim crashed hard")!=std::string::npos) failure=text;
    }
    bool Pending() override { return false; }
    bool ProcessIdle() override { return false; }
    void SleepAlertable(U ms) override { Check(ms==100);std::this_thread::yield(); }
    void FloatControl(U value,U mask) override { Check(value==0x20000 && mask==0x30000); }
    static std::int64_t Clock() { return 7654321; }
    std::unique_ptr<SimBoot> Launch(LaunchInfoBase& info) {
        Check(info.mUnknown68==Focus());
        if (FailLaunch()) return {};
        auto boot=std::make_unique<SimBoot>();
        auto& sim=boot->State();
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        return boot;
    }
    void Run() {
        gpg::GetLogBuffer()->AddTarget(this);
        const char* args[]{"fixture",Interlocked()?"/INTERLOCKED":""};
        CommandLine options(2,args);
        Host host(*this,options);
        U phase;
        {
            SimDriverStart start;
            start.clients=std::make_unique<Clients>(*this);
            if (Replay()) start.replay=std::make_unique<ReplayStream>(*this);
            auto launch=std::make_shared<LaunchInfoNew>();
            launch->mUnknown68=Focus();
            start.launch=launch;
            start.commandSource=Source();
            SimDriverConsole::Interlocked=trial ? Interlocked():false;
            SimDriverRuntime owner(host,std::move(start),[&](LaunchInfoBase& info) {
                return Launch(info);
            },Clock);
            auto& queue=owner.Control();
            auto& driver=owner.Commands();
            Check(SimDriverConsole::Interlocked==Interlocked());
            Check(driver.mEpoch==Clock() && driver.mBeat==1 && driver.mFocusArmy==Focus());
            Check(queue.FrameEvent()==&frame && queue.PresentedBeat()==~0u);
            driver.Slot10();
            Check(driver.Slot2C()==0.f);
            auto take=[&] {
                auto out=owner.TakeFrame();
                Check(bool(out));
                Receive(out->mBeat,out->mFocusArmy);
            };
            for (U i=0;i<Frames();++i) {
                if (i && Interlocked()) {
                    while (queue.State()!=SimSaveDriver::Ready) std::this_thread::yield();
                    owner.Poll();
                }
                take();
            }
            if (FailStep() || FailLaunch()) Check(!owner.TakeFrame());
            Check(!frameReady && launch.use_count()==1);
            owner.Shutdown();
            owner.Shutdown();
            phase=queue.State();
            if (!FailLaunch()) take();
            Check(!queue.FramePending() && !owner.TakeFrame());
            queue.Request(std::make_shared<Request>(*this));
        }
        Finish(phase);
    }
};
} // namespace driverruntime
int main(int argc,char** argv) { return driverruntime::Cases<driverruntime::Native>(argc,argv); }
