#include "driverissue_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimDriverConsole.h"
#include "../src/moho/SimSaveDriver.h"
#include "../src/moho/TimeBar.h"

namespace driverissue {
using namespace Moho;
struct Native final : Script, CClientManagerImpl, SimIssueHost {
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher publisher{sim};
    CMarshaller send{*this};
    CSimDriver driver{send,Clock};
    SimSaveDriver queue{driver,sim,Clock};
    Native() : CClientManagerImpl(1,1,false) {}
    static std::int64_t Clock() { return ticks; }
    void SetupWorker(const char* name,int priority) override {
        Check(!std::strcmp(name,"Issue") && priority==2);
    }
    void Wait(U ms) override {
        Check(queue.NextBeat()==1);
        if (Script::Wait(ms)) queue.StopIssue();
    }
    void Poll() override { Script::Poll(); }
    ClientBeat PartiallyQueuedBeat() const override { std::printf(" Q");return Partial(); }
    ClientBeat AvailableBeat() const override { std::printf(" A");return Available(); }
    int EffectiveGameSpeed() const override { std::printf(" G");return Speed(); }
    void Broadcast(const CMessage& m) override {
        if (m.Type()==3) { Check(!pass);return; }
        Check(m.Type()==0);
        clients::Packet(m.Data(),m.Size());
    }
    void Run() {
        gpg::time::gFrequency=Frequency();
        gpg::time::gSecondsPerTick=1.f/Frequency();
        SimDriverConsole::Lag=Lag();
        SimDriverConsole::IssueThreadDebugLevel=Debug();
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mPausedBy=Paused()?1:-1;
        sim.mBeat=Presented();
        driver.mEpoch=Epoch();
        queue.PublishFrame(publisher);
        Check(queue.TryTakeFrame()->mBeat==Presented());
        for (U i=0;i<Depth();++i) queue.PublishFrame(publisher);
        if (Held()) queue.Hold();
        queue.SetPhase(SimSaveDriver::Phase(Phase()));
        Check(queue.LastRelease()==Released());
        driver.mBeat=Issued();
        driver.mPendingSince=Pending();
        int signals=0;
        driver.mSignal=[&] { ++signals; };
        Begin();
        queue.RunIssue(*this);
        Check(signals==1);
        Trace(driver.mBeat,driver.mPendingSince,queue.State(),TimeBar::Thread().color);
    }
};
} // namespace driverissue
int main(int argc,char** argv) { return driverissue::Cases<driverissue::Native>(argc,argv); }
