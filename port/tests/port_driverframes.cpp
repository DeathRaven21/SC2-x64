#include "driverframes_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/MohoApp.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimSaveDriver.h"
#include "../src/moho/StatValues.h"

namespace driverframes {
using namespace Moho;
struct Local final : CClientManagerImpl {
    Script& script;
    Local(Script& s) : CClientManagerImpl(1,1,false),script(s) {}
    void Broadcast(const CMessage& m) override { clients::Packet(m.Data(),m.Size()); }
    void Poll() override { script.Poll(); }
    void EjectOthers() override { std::printf(" E"); }
};
struct Native final : Script, MohoAppHost {
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher publisher{sim};
    Local local{*this};
    CMarshaller send{local};
    CSimDriver driver{send,Clock};
    SimSaveDriver queue{driver,sim,Clock};
    static inline U advance=0;
    static std::int64_t Clock() {
        auto now=ticks;
        ticks+=advance;
        advance=0;
        return now;
    }
    void Begin() {
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mEntities=&entities;
        driver.mEpoch=Epoch();
        driver.mSignal=[&] { Wake(); };
        queue.BindFrameEvent(&frameEvent,[&](void* p,bool active) {
            Check(p==&frameEvent);
            Event(active);
        });
        Check(&driver.Clients()==&local && queue.FrameEvent()==&frameEvent);
        Check(!queue.TryTakeFrame());
        auto* sync=GetFloatStat(EngineStats::Get(),"Sim_Sync");
        SetStatValue(*sync,0.f);
    }
    void Eject() {
        driver.EjectOthers();
        Check(driver.mPendingSince==ticks-Epoch());
    }
    void Acquire() {
        queue.SetPhase(SimSaveDriver::Stepping);
        Check(&queue.AcquireSim(*this)==&sim);
        queue.ReleaseSim();
    }
    void Push() {
        sim.mBeat=beat;
        sim.mPausedBy=PausedBy();
        sim.mStopped=Stopped();
        driver.mFocusArmy=Focus();
        driver.mInputFlag=Flag();
        advance=Cost();
        queue.PublishFrame(publisher);
        Check(sim.mFocusArmy==U(Focus()) && SIM_Control(sim).mInputFlag==Flag());
        Check(sim.mBeat==++beat);
        ++step;
    }
    void Trace() {
        auto* sync=EngineStats::Get().GetItem("Sim_Sync",false);
        Check(sync && sync->mType==STAT_TYPE_FLOAT && (!step || sync->mMode==STAT_PULSE_TICK));
        State(queue.PresentedBeat(),queue.LastRelease(),queue.FramePending(),U(sync->mValue.load()));
    }
    void CheckSynchronous() {
        queue.SetPhase(SimSaveDriver::Ready);
        queue.Poll(true,[] { Check(false); });
    }
    void Take(bool fast) {
        auto frame=fast?queue.TryTakeFrame():queue.TakeFrame(*this);
        Check(frame && queue.PresentedBeat()==frame->mBeat);
        Received(frame->mBeat,frame->mFocusArmy,frame->mPausedBy,frame->mStopped);
    }
    void Stop() {
        queue.SetPhase(SimSaveDriver::Stopped);
        if (!frameEvent) Check(!queue.TakeFrame(*this) && !queue.TryTakeFrame());
    }
    void SleepAlertable(unsigned ms) override {
        Check(!queue.FramePending());
        if (Sleep(ms)) {
            if (acquiring) queue.SetPhase(SimSaveDriver::Idle);
            else Push();
        }
    }
    bool Pending() override { Check(!queue.FramePending()); return Script::Pending(); }
    void Dispatch() override { Script::Dispatch(); }
    bool ProcessIdle() override { return Idle(); }
    bool BeginInput() override { std::abort(); }
    void EndInput() override { std::abort(); }
    bool StartGui() override { std::abort(); }
    void CheckGuiVersion(int,int,bool) override { std::abort(); }
    void ConstructGuiApp() override { std::abort(); }
    void DestroyGuiApp() override { std::abort(); }
    bool QueryPlatform(unsigned&) override { std::abort(); }
    void InitializeControls() override { std::abort(); }
    void InitializeCom() override { std::abort(); }
    void InitializeSymbols() override { std::abort(); }
    void InitializeExceptions() override { std::abort(); }
    void RequestExit(unsigned) override { std::abort(); }
    void FloatControl(unsigned,unsigned) override { std::abort(); }
    void ShutdownManagedWindows() override { std::abort(); }
    void ShutdownSymbols() override { std::abort(); }
    void OnExit() override { std::abort(); }
    void StopGui() override { std::abort(); }
};
} // namespace driverframes
int main(int argc,char** argv) {
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=0.125f;
    return driverframes::Cases<driverframes::Native>(argc,argv);
}
