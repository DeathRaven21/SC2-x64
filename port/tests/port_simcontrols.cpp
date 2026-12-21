#include "simcontrols_fixture.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"

namespace simcontrols {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native final : SimControlActions {
    Sim sim;
    Army armies[4];
    SimulationCommandSink sink{sim};
    SimControlState& state=SIM_Control(sim);
    void Terminated(SimArmy& army,U sender) override { Show(100+Index(army));Show(sender); }
    void Quit(SimArmy& army,U sender) override { Show(200+Index(army));Show(sender); }
    void Issue(SimArmy& army,const SArmyCommand& cmd) override {
        Show(300+Index(army));Show(cmd.mType);Show(cmd.mSender);Show(cmd.mArmy);
    }
    U Index(SimArmy& a) const { return U(&static_cast<Army&>(a)-armies); }
    Native(const Sample& x) {
        state.actions=this;
        sim.mBeat=x.beat;sim.mTick=int(x.tick);
        sim.mPausedBy=int(x.paused);sim.mSingleStep=x.step;
        state.rounds=x.rounds;state.betsEnabled=x.enabled;
        sim.mRequestState=x.state;sim.mRequestSource=x.challenger;sim.mRequestTarget=x.target;
        for (U j=0;j<x.players;++j) {
            sim.mConsole.mNames.push_back("p");
            state.players.push_back({x.id[j],int(x.pauses[j])});
        }
        for (U j=0;j<4;++j) {
            sim.mArmies.push_back(armies+j);
            for (U k=0;k<5;++k) if (x.mask[j]&(1<<k)) armies[j].mVariable.mSetC0.Add(k);
            state.history[x.bt&127][j]=x.local[j];
        }
        state.traceEnabled=true;
        sink.SetCommandSource(x.source);
    }
    void Fire(const Sample& x) {
        switch (x.kind) {
        case 0:sink.CommandSourceTerminated();break;
        case 1:sink.CheckSync({x.remote[0],x.remote[1],x.remote[2],x.remote[3]},x.bt);break;
        case 2:sink.Pause();break;
        case 3:sink.Resume();break;
        case 4:sink.QuitGame();break;
        case 5:sink.RequestBet();break;
        case 6:sink.RespondToBet(x.accept);break;
        case 7:sink.SingleStep();break;
        case 8:sink.Pause();sink.SingleStep();sink.CommandSourceTerminated();break;
        case 9:sink.IssueArmyCommand({EArmyCommandType(2),x.owner,x.army,{}});break;
        }
    }
    void Report(const Sample&) {
        Show(sim.mConsole.mSender);Show(sim.mPausedBy);Show(sim.mSingleStep);
        Show(sim.mRequestState);Show(sim.mRequestSource);Show(state.rounds);
        Show(sim.mRequestTarget);Show(state.betsEnabled);
        for (auto& p:state.players) Show(p.pauses);
        Show(state.traceEnabled);Show(U(state.discrepancies.size()));
        for (auto& d:state.discrepancies) {
            Show(d.beat);Show(d.sender);
            for (auto v:d.local) Show(v);
            for (auto v:d.remote) Show(v);
        }
        U digest[4];sim.mSync.Final(digest);
        for (auto v:digest) Show(v);
    }
};
} // namespace simcontrols
int main(int argc,char** argv) { return simcontrols::Run<simcontrols::Native>(argc,argv); }
