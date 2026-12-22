#include "freshscript.h"
#include "armystatus_fixture.h"
#include "../src/moho/ArmyStatusLua.h"
#include "../src/moho/SimulationControl.h"

namespace armystatus {
using namespace Moho;
static void Play(Sim& sim,const Trial& d) {
    Show(sim.mArmyStatsSyncRequested);
    freshscript::Probe(sim.mLua,d.probe);
    for (auto* army:sim.mArmies) Show(army->mVariable.mUnknown160);
    Show(sim.mArmyStatsSyncRequested);
    sim.mArmyStatsSyncRequested=false;
    freshscript::Probe(sim.mLua,"RequestAllArmyStatsSyncArmy()");
    Show(sim.mArmyStatsSyncRequested);
    auto& state=SIM_Control(sim);
    freshscript::Probe(sim.mLua,d.Selection());
    Show(U(state.mStatsArmy));
    Show(sim.mArmyStatsSyncRequested);
    auto trace=[&] {
        Show(state.mXMLStatsRequested);Show(sim.mArmyStatsSyncRequested);
        Show(state.mEliminatedStats);Show(state.mVictoryStats);
        Show(sim.mOthersEjected);Show(sim.mStopped);
    };
    state.mXMLStatsRequested=d.flags&1;sim.mArmyStatsSyncRequested=d.flags&2;
    state.mEliminatedStats=d.flags&4;state.mVictoryStats=d.flags&8;
    sim.mOthersEjected=d.flags&16;
    freshscript::Probe(sim.mLua,d.Requests());trace();
    for (auto* fn:{"SubmitEliminatedArmyStats()","SubmitVictoryArmyStats()","SubmitXMLArmyStats()","EndGame()"}) {
        freshscript::Probe(sim.mLua,fn);
        trace();
    }
    sim.mArmyStatsSyncRequested=false;
    state.mEliminatedStats=true;state.mVictoryStats=false;
    SubmitVictoryArmyStats(sim);
    trace();
    state.mXMLStatsRequested=sim.mArmyStatsSyncRequested=false;
    freshscript::Probe(sim.mLua,"RequestAllArmyStatsSyncArmy() SubmitXMLArmyStats() SetArmyStatsSyncArmy(-17)");
    trace();
    Show(U(state.mStatsArmy));
}
} // namespace armystatus

int main(int argc,char** argv) {
    return freshscript::Cases<armystatus::Trial,Moho::ArmyStatusLuaBindings>(argc,argv,armystatus::Play);
}
