#include "ArmyStatusLua.h"
#include "AiSkirmishEvent.h"
#include "AiSkirmishStrategicManager.h"
#include "AniLuaInternal.h"
#include "CAiBrain.h"
#include "Sim.h"
#include "CommandDecoder.h"
#include "SimulationControl.h"
#include "SimArmy.h"
#include "SimLuaContext.h"

namespace Moho {
void SubmitVictoryArmyStats(Sim& sim) {                                      // 0x87e800
    auto& state=SIM_Control(sim);
    sim.mArmyStatsSyncRequested=true;
    state.mEliminatedStats=false;
    state.mVictoryStats=true;
}

namespace {
using ani_lua::Invoke;

int OutOfGame(lua_State* L) {                                                // 0x821030
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    lua_pushboolean(L,army.mVariable.mUnknown160);
    return 1;
}

AiSkirmishTeamManager* LeaderTeam(SimArmy& army) {
    auto* brain=army.GetBrain();
    auto* strategy=brain ? brain->GetStrategicManager():nullptr;
    auto* team=strategy ? strategy->mTeam:nullptr;
    return team && team->mLeader==army.mConstant.mIndex ? team:nullptr;
}

int SetOutOfGame(lua_State* L) {                                             // 0x821110
    auto& sim=RequireLuaSimulation(L);
    auto& army=RequireLuaArmy(sim,LuaArgument(L,1));
    army.mVariable.mUnknown160=true;
    if (auto* team=LeaderTeam(army)) team->SelectLeader(army);
    // Update each surviving team's target through its current leader.
    // The original snapshots the list after electing the replacement.
    auto armies=sim.mArmies;
    for (auto* side:armies) {
        if (!side) continue;
        if (auto* team=LeaderTeam(*side)) team->SelectTarget(*side);
    }
    return 0;
}

int EndGame(lua_State* L) {                                                  // 0x87f1b0, 0x87f230
    SimulationCommandSink(RequireLuaSimulation(L)).EjectOthers();
    return 0;
}

// The original setters only record requests. The flags are independent:
// elimination leaves the victory bit intact, victory clears elimination.
template<bool victory> int OutcomeStats(lua_State* L) {                       // 0x898580, 0x898630
    auto& sim=RequireLuaSimulation(L);
    if constexpr (victory) SubmitVictoryArmyStats(sim);
    else {
        sim.mArmyStatsSyncRequested=true;
        SIM_Control(sim).mEliminatedStats=true;
    }
    return 0;
}
int SetStatsArmy(lua_State* L) {                                             // 0x898490, 0x89d950
    SIM_Control(RequireLuaSimulation(L)).mStatsArmy=LuaArgument(L,1).ToInteger();
    return 0;
}

int XMLStats(lua_State* L) {                                                 // 0x8986e0
    SIM_Control(RequireLuaSimulation(L)).mXMLStatsRequested=true;
    return 0;
}

int RequestStats(lua_State* L) {                                             // 0x898700, 0x898780
    RequireLuaSimulation(L).mArmyStatsSyncRequested=true;
    return 0;
}

const LuaBinding globals[]={
    {"ArmyIsOutOfGame","ArmyIsOutOfGame(army) -- return true if the indicated army has been defeated.",
        Invoke<OutOfGame>},
    {"SetArmyOutOfGame","SetArmyOutOfGame(army) -- indicate that the supplied army has been defeated.",
        Invoke<SetOutOfGame>},
    {"EndGame","Signal the end of the game.  Acts like a permanent pause.",Invoke<EndGame>},
    {"SetArmyStatsSyncArmy","Set the army index for which to sync army stats (-1 for none)",Invoke<SetStatsArmy>},
    {"SubmitEliminatedArmyStats","Request that we submit xml army stats to gpg.net.",Invoke<OutcomeStats<false>>},
    {"SubmitVictoryArmyStats","Request that we submit xml army stats to gpg.net.",Invoke<OutcomeStats<true>>},
    {"SubmitXMLArmyStats","Request that we submit xml army stats to gpg.net.",Invoke<XMLStats>},
    {"RequestAllArmyStatsSyncArmy","Request to sync the army stats info ",Invoke<RequestStats>},
};
} // namespace

ArmyStatusLuaBindings::ArmyStatusLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
