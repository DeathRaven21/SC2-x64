#include "SimArmy.h"
#include "ArmyStats.h"
#include "CommandQueue.h"
#include "RefDigest.h"
#include "Unit.h"
#include "UnitLifecycle.h"

namespace Moho {
void SimArmy::WritePlatoonStats(Unit& unit) {
    auto path="AIDebug_"+unit.StatsName();
    ESquadClass squad=SQUADCLASS_Unassigned;
    auto* platoon=FindPlatoon(unit,squad);
    if (!platoon) return;
    auto* stats=GetStats();
    if (!stats) return;
    stats->Set((path+"_PlatoonName").c_str(),platoon->mUniqueName.c_str());
    AI_LUA_RegisterEnums();
    stats->Set((path+"_SquadClass").c_str(),REF_GetLexical(gpg::REF_MakeDynamic(&squad)));
    stats->Set((path+"_AIPlan").c_str(),platoon->mAI.c_str());
}

// This helper follows Unit::Update in the image but has no call from it.
void WriteUnitAIStats(Unit& unit) {
    if (!unit.mLifecycle || !unit.mLifecycle->mUnknown9AA || !unit.mArmy) return;
    unit.mArmy->WritePlatoonStats(unit);
    auto* stats=unit.mArmy->GetStats();
    if (!stats) return;
    auto path="AIDebug_"+unit.StatsName()+"_UnitStates";
    stats->Remove(path.c_str());
    if (!unit.mCommandQueue || !unit.mCommandQueue->Front())
        stats->Add((path+"_Idle").c_str(),1);
    UNIT_RegisterEnums();
    // The original preincrements before comparing against 54 at the loop tail.
    for (int i=2;i<=55;++i) {
        if (!unit.HasState(i)) continue;
        auto state=EUnitState(i);
        auto name=REF_GetLexical(gpg::REF_MakeDynamic(&state));
        stats->Add((path+"_"+name).c_str(),1);
    }
}
} // namespace Moho
