#include "SimArmy.h"
#include "AiBuilder.h"
#include "ArmyDebug.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "Entity.h"
#include "EntityDB.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimBeat.h"
#include "SimConsole.h"
#include "SimEconomy.h"
#include <stdexcept>

namespace Moho {
namespace {
template<class T> T Setting(Sim& sim,const char* name) {
    auto* value=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
    if (!value) throw std::logic_error(name);
    return value->Get(sim);
}
} // namespace

void SimArmy::UpdateFocus(unsigned focus) {
    if (focus==~0u) {
        if (auto* sim=GetSim()) focus=sim->mPreviousFocusArmy;
    }
    mVariable.mUnknownB8=focus==~0u || IsAlly(focus);
}

void SimArmy::SetAlliance(unsigned index,EAlliance kind) {
    for (int i=0;i<3;++i) {
        auto& set=mVariable.mSets[i];
        if (i==int(kind)) set.Add(index);
        else set.Remove(index);
    }
    auto* sim=GetSim();
    if (!sim || !sim->mEntities) return;
    for (auto& entry:sim->mEntities->Entries()) {
        auto* e=entry.second;
        if (e && e->mArmy==this && e->mSim) e->mDirty.MoveToTailOf(&e->mSim->mDirty);
    }
}

void SimArmy::Tick() {
    auto* sim=GetSim();
    auto* stats=GetStats();
    if (!sim || !stats) throw std::logic_error("army tick requires a simulation and statistics");
    PulseStats(*stats->Root(),STAT_PULSE_TICK);
    if (mVariable.mUnknown16C>0) --mVariable.mUnknown16C;
    UpdateFocus(sim->mFocusArmy);
    CullPlatoons();
    auto* economy=GetEconomy();
    if (!economy) throw std::logic_error("army tick requires an economy");
    economy->Update();
    if (unsigned(sim->mTick)>10) stats->PollTriggers();
    if (unsigned(sim->mTick)%30==mConstant.mIndex && mInfluenceMap) mInfluenceMap->Update();
    if (auto* current=GetStats()) {
        current->Set("UnitCap_Current",UnitCapUsed());
        current->Set("UnitCap_MaxCap",UnitCap());
    }
    TickAiStages(*this);

    DrawPlayableArea(*sim,*this);
    // 0x80e624 instantiates this variable, but discards its value.
    Setting<bool>(*sim,"AI_DebugPlatoons");
    if (Setting<bool>(*sim,"AI_RenderDebugAttackVectors")) {
        auto* brain=GetBrain();
        if (!brain) throw std::logic_error("attack vector display requires an AI brain");
        int index=Setting<int>(*sim,"AI_DebugArmyIndex");
        if (index>=0) {
            brain->mCurrentEnemy=unsigned(index)<sim->mArmies.size() ? sim->mArmies[index] : nullptr;
            brain->RebuildAttackVectors();
        }
        DrawAttackVectors(*brain);
    }
    if (Setting<bool>(*sim,"AI_DebugPathGraphs")) {
        auto* brain=GetBrain();
        if (!brain) throw std::logic_error("path display requires an AI brain");
        DrawPathGraph(*brain);
    }
    mVariable.mValues17C[2]=UnitCap();
    mVariable.mValues17C[3]=UnitCapUsed();
}

void SimBeatServices::TickArmy(SimArmy& army) { army.Tick(); }
} // namespace Moho
