#include "ArmyScore.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "SimArmy.h"
#include "SimFrame.h"
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
int CalculateArmyScore(CAiBrain& brain) {
    std::vector<LuaObject> results;
    if (!brain.Table().State() || !brain.Call("CalculateScore",results) ||
        results.empty() || !results.front().Push()) return 0;
    auto* L=results.front().State();
    float value=lua_tonumber(L,-1);
    lua_pop(L,1);
    return value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
}

ArmyScore CollectArmyScore(CArmyStats& stats) {
    ArmyScore score;
    auto read=[&](const char* name) {
        // The integer accessor creates a missing counter but preserves the
        // type of an existing one. The report reads that value as a float.
        auto* item=stats.CachedInt(name);
        score[name]=item ? StatFloat(*item):0.f;
    };
    read("Units_History");
    auto* brain=stats.Owner();
    auto* sim=brain ? brain->mSim:nullptr;
    auto* rules=sim ? sim->mRules:nullptr;
    score["Units_Experimentals_Built"]=rules ?
        stats.GetBlueprintStat("Units_History",rules->LookupCategory("EXPERIMENTAL")):0.f;
    for (const char* name:{
        "Units_Killed","Enemies_Killed","Enemies_Experimentals_Destroyed","Enemies_Commanders_Destroyed",
        "Units_TotalDamageDealt","Units_TotalDamageReceive","Economy_TotalProduced_Mass",
        "Economy_TotalConsumed_Mass","Economy_Reclaimed_Mass","Economy_TotalProduced_Energy",
        "Economy_TotalConsumed_Energy","Economy_TotalProduced_Research","Economy_Income_Research",
        "Economy_Research_Units_Unlocked","Economy_Research_Learned_Count","Experience_Earned"
    }) read(name);
    // The x87 path converts the unsigned tick before multiplying by the
    // binary32 seconds-per-tick value. Round to binary32 only at the store.
    score["Time_Played"]=sim ? float(double(unsigned(sim->mTick))*double(.1f)):0.f;
    score["TotalScore"]=brain ? float(CalculateArmyScore(*brain)):0.f;
    return score;
}

void PublishArmyScores(Sim& sim,SimFrame& frame) {
    if (sim.mArmyStatsSyncRequested) {
        for (unsigned i=0;i<sim.mArmies.size();++i) {
            auto* army=sim.mArmies[i];
            if (auto* stats=army ? army->GetStats():nullptr)
                frame.mArmyScores[int(i)]=CollectArmyScore(*stats);                // 0x87f980
        }
    }
    frame.mArmyStatsSyncRequested=sim.mArmyStatsSyncRequested;
    sim.mArmyStatsSyncRequested=false;
}
} // namespace Moho
