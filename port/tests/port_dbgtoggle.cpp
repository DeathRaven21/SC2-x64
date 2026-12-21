#include "dbgtoggle_fixture.h"
#include "../src/moho/DebugOverlay.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"

namespace dbgtoggle {
using namespace Moho;
struct Driver final : SimBeatServices {
    void BindRules(Sim&) override {}
    void UpdatePaths(int) override {}
    void UpdateRecon(IAiReconDB&,unsigned) override {}
    void AfterRecon() override {}
    void AfterEntities() override {}
    void UpdateDecals(Sim&) override {}
    void UpdateChecksum(Sim&) override {}
};

void BindDrivers() {
    Driver a,b;
    Sim sim;
    sim.mStopped=true;
    sim.mConsole.mCheatsEnabled=true;
    SIM_ExecuteCommand(sim,"dbg weapons");
    Check(sim.mDebugOverlays.size()==1 && sim.mDebugOverlays.front()->Empty());
    sim.mBeatServices=&a;
    SIM_Advance(sim,1);
    Check(!a.mListeners.Empty() && sim.mPendingRequest);
    sim.mPendingRequest.reset();
    sim.mBeatServices=&b;
    SIM_Advance(sim,1);
    Check(a.mListeners.Empty() && !b.mListeners.Empty() && sim.mPendingRequest);
    SIM_ExecuteCommand(sim,"dbg w");
    Check(b.mListeners.Empty() && sim.mDebugOverlays.empty());
}

struct Native {
    Driver driver;
    ScriptState vm;
    Sim sim;
    CSimConCommand* command;
    Native() {
        SIM_RegisterVariables();
        command=CSimConCommand::Find("dbg");
        Check(command && !command->mUnrestricted && !command->AsVariable());
        BindDrivers();
        sim.mLua=vm.Get();
        sim.mBeatServices=&driver;
    }
    void Direct(bool enabled) {
        sim.mConsole.mCheatsEnabled=enabled;
        command->Execute(sim,{"dbg",""},{});
    }
    void Execute(const char* line,bool enabled) {
        sim.mConsole.mCheatsEnabled=enabled;
        SIM_ExecuteCommand(sim,line);
    }
    void Show() {
        for (auto& text:sim.mConsole.mMessages) std::printf("[%s]",text.c_str());
        sim.mConsole.mMessages.clear();
        auto* root=&driver.mListeners;
        U count=0;
        for (auto* p=root->mNext;p!=root;p=p->mNext) {
            auto* active=dynamic_cast<RDebugOverlay*>(static_cast<SimBeatListener*>(p));
            Check(active && count<sim.mDebugOverlays.size() && active==sim.mDebugOverlays[count].get());
            Check(p->mNext->mPrev==p && p->mPrev->mNext==p);
            std::printf(" %s",active->GetClass()->GetName());
            ++count;
        }
        Check(count==sim.mDebugOverlays.size());
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
    }
};
} // namespace dbgtoggle

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return dbgtoggle::Run<dbgtoggle::Native>(argc,argv);
}
