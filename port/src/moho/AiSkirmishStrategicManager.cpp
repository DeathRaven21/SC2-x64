#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "InfluenceMap.h"
#include "gpg/Log.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cstring>

namespace Moho {
namespace {
const char* PickBase(CAiBrain& brain,const std::vector<std::string>& names) {
    if (!brain.mSim || !brain.mSim->mRandom) throw std::logic_error("missing skirmish random stream");
    auto index=brain.mSim->mRandom->mTwister.Integer(0,unsigned(names.size()));
    // The original consumes the random word even for a zero-length list.
    return names.empty() ? nullptr:names[index].c_str();
}
} // namespace

bool AiSkirmishStrategicManager::TestFlag(const std::string& name) const {
    auto it=mFlags.find(name);
    return it!=mFlags.end() && it->second;
}

bool AiSkirmishStrategicManager::HasFreeMassPoint() const {
    for (const auto& [name,base]:mBases)
        if (base && base->mState->mActive && base->HasFreeMassPoint()) return true;
    return false;
}

AiSkirmishBase* AiSkirmishStrategicManager::BaseNeedingEngineer() const {
    for (const auto& [name,base]:mBases)
        if (base && base->mState->mActive && base->mState->mNeedEngineer) return base;
    return nullptr;
}

AiSkirmishBase* AiSkirmishStrategicManager::BaseNeedingDefenses() const {
    for (const auto& [name,base]:mBases) {
        if (name=="INITIAL" || !base || !base->mState->mActive) continue;
        auto* map=mBrain->mArmy ? mBrain->mArmy->GetInfluenceMap():nullptr;
        if (!map) throw std::logic_error("missing skirmish influence map");
        auto pos=base->mPosition;
        int surface=map->ThreatAt(pos,1,true,THREATTYPE_StructureAntiSurface,ALLIANCE_Ally);
        int air=map->ThreatAt(pos,1,true,THREATTYPE_StructureAntiAir,ALLIANCE_Ally);
        if (surface+air==0) return base;
    }
    return nullptr;
}

void AiSkirmishStrategicManager::SetArchetype(const std::string& name) {
    mArchetype=mBrain->mSim->mRules->FindSkirmishArchetype(RResId(name.c_str()));
}

const char* AiSkirmishStrategicManager::PickStartingBase() const {
    return PickBase(*mBrain,mArchetype->mStartingBases);
}

const char* AiSkirmishStrategicManager::PickExpansionBase() const {
    return PickBase(*mBrain,mArchetype->mExpansionBases);
}

AiSkirmishStrategicManager* CAiBrain::GetStrategicManager() const {
    return dynamic_cast<AiSkirmishStrategicManager*>(mCommandSpending);
}

AiSkirmishStrategicManager::AiSkirmishStrategicManager(
    CAiBrain& brain,Sim& sim,RAiSkirmishArchetypeBlueprint& plan)
    : AiSkirmishSpending(brain,sim),AiSkirmishStrategicTask(*this),mArchetype(&plan),
      mEvents(std::make_unique<AiSkirmishEventManager>()) {
    mEvents->mBrain=&brain;
    ApplyPlan(plan);
}

void AiSkirmishStrategicManager::OnUnitVeterancy(Unit& unit) {
    if (!mBrain->mSim || !mBrain->mSim->mRules) throw std::logic_error("missing skirmish rules");
    auto factories=mBrain->mSim->mRules->ParseCategory("FACTORY");
    auto* bp=unit.GetUnitBlueprint();
    if (bp && factories.mSet.Contains(bp->mBlueprintOrdinal)) mResources->RefreshFactoryDemand();
}
void AiSkirmishResponse::Trigger() {
    if (mExhausted) return;
    for (auto* event:mEvents) if (!event->mTriggered) return;
    if (!mBlueprint) throw std::logic_error("missing skirmish response blueprint");
    if (mBlueprint->mAnnounceResponse)
        gpg::LOG_Printf("*AI DEBUG: All events for event were true; performing response - Response Name = %s",
                        mBlueprint->mBlueprintId.c_str());
    mCount=int(unsigned(mCount)+1u);
    int maximum=mBlueprint->mResponseCountMaximum;
    if (maximum>0 && mCount>=maximum) mExhausted=true;
    Apply();
}

void AiSkirmishEvent::Notify() {
    for (auto* response:mResponses) response->Trigger();
}

namespace {
void NotifyUnitEvents(const std::vector<AiSkirmishEvent*>& events,Unit& unit) {
    for (auto* event:events) {
        auto* bp=unit.GetUnitBlueprint();
        if (!bp || !event->mCategory.mSet.Contains(bp->mBlueprintOrdinal)) continue;
        event->mCount=int(unsigned(event->mCount)+1u);
        if (event->mCount>=event->mSpec.mMinimum) {
            event->mTriggered=true;
            event->Notify();
        }
    }
}

bool InRange(const Unit& unit,const AiSkirmishDefensivePoint& point) {
    auto& pos=unit.GetPosition();
    float dx=pos.x-point.mPosition.x,dz=pos.z-point.mPosition.z;
    return dz*dz+dx*dx<625.f;
}
} // namespace

void AiSkirmishEventManager::UnitCompleted(Unit& unit) {
    NotifyUnitEvents(mEvents[ESKIRMISHEVENT_UnitConstructed],unit);
}

void AiSkirmishEventManager::UnitDestroyed(Unit& unit) {
    NotifyUnitEvents(mEvents[ESKIRMISHEVENT_UnitDestroyed],unit);
}

void AiSkirmishEventManager::EnemyDamageTaken(Unit& attacker) {
    NotifyUnitEvents(mEvents[ESKIRMISHEVENT_EnemyDamageTaken],attacker);
}

namespace {
AiSkirmishStrategicManager* TeammateManager(SimArmy& owner,unsigned index) {
    auto* sim=owner.GetSim();
    if (!sim || index>=sim->mArmies.size()) return nullptr;
    auto* army=sim->mArmies[index];
    if (!army || army==&owner || army->mVariable.mUnknown160) return nullptr;
    auto* brain=army->GetBrain();
    return brain ? brain->GetStrategicManager():nullptr;
}
} // namespace

bool AiSkirmishTeamManager::TeammateHasBase(SimArmy& owner,const gpg::Vector3& point) const {
    for (auto index:mArmies) {
        auto* strategy=TeammateManager(owner,index);
        if (strategy && strategy->HasBaseAt(point)) return true;
    }
    return false;
}

AiSkirmishBase* AiSkirmishTeamManager::TeammateNearest(SimArmy& owner,const gpg::Vector3& point) const {
    AiSkirmishBase* result=nullptr;
    // 0x97755f replaces the candidate for every eligible teammate, including null results.
    for (auto index:mArmies) {
        if (auto* strategy=TeammateManager(owner,index)) result=strategy->NearestActive(point);
    }
    return result;
}

void AiSkirmishTeamManager::EnemyDamageTaken(SimArmy& owner,Unit& attacker) const {
    // Forward to the teammate's local events. Re-entering the team's
    // dispatch on that manager would send the damage back to the owner.
    for (std::size_t i=0;i<mArmies.size();++i)
        if (auto* strategy=TeammateManager(owner,mArmies[i]))
            strategy->mEvents->EnemyDamageTaken(attacker);
}

void AiSkirmishStrategicManager::EnemyDamageTaken(Unit& attacker) {
    mEvents->EnemyDamageTaken(attacker);
    if (mTeam && mTeam->mArmies.size()>1) {
        if (!mBrain->mArmy) throw std::logic_error("missing skirmish team owner");
        mTeam->EnemyDamageTaken(*mBrain->mArmy,attacker);
    }
}

void AiSkirmishEventManager::ResearchUnlocked(const std::string& name) {
    for (auto* event:mEvents[ESKIRMISHEVENT_ResearchUnlocked]) {
        for (auto& key:event->mSpec.mEventStrings) {
            if (std::strcmp(name.c_str(),key.c_str())!=0) continue;
            event->mTriggered=true;
            event->Notify();
            break;
        }
    }
}

void AiSkirmishDefensivePoint::UnitCompleted(Unit& unit) {
    if (!unit.HasCategory("DEFENSE")) return;
    ++mDefenses[unit.GetUnitBlueprint()->mBlueprintId];
    mOccupied=true;
}

void AiSkirmishDefensivePoint::UnitDestroyed(Unit& unit) {
    if (!unit.HasCategory("DEFENSE")) return;
    auto it=mDefenses.find(unit.GetUnitBlueprint()->mBlueprintId);
    if (it!=mDefenses.end()) {
        if (it->second>0) --it->second;
        else gpg::LOG_Printf("AI Skirmish Defensive Point: Removing item not added to units count table");
    }
    for (auto& entry:mDefenses) if (entry.second>0) return;
    mOccupied=false;
}

int AiSkirmishDefensivePoint::Count(Unit& unit) const {
    return Count(unit.GetUnitBlueprint()->mBlueprintId);
}
int AiSkirmishDefensivePoint::Count(const std::string& key) const {
    auto it=mDefenses.find(key);
    return it!=mDefenses.end() ? it->second:0;
}

void AiSkirmishStrategicManager::UnitCompleted(Unit& unit) {
    mEvents->UnitCompleted(unit);
    if (!mBrain->mSim || !mBrain->mSim->mRules) throw std::logic_error("missing skirmish rules");
    auto& rules=*mBrain->mSim->mRules;
    auto producers=rules.ParseCategory("MASSPRODUCTION, ENERGYPRODUCTION, FACTORY");
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) throw std::logic_error("completed unit has no blueprint");
    if (producers.mSet.Contains(bp->mBlueprintOrdinal)) mResources->AddProducer(unit);
    if (bp->Query10()) return;
    auto factories=rules.ParseCategory("FACTORY");
    if (factories.mSet.Contains(bp->mBlueprintOrdinal)) mResources->AddFactory(unit);
    for (auto* point:mDefensivePoints)
        if (InRange(unit,*point)) point->UnitCompleted(unit);
}

void AiSkirmishStrategicManager::UnitDestroyed(Unit& unit) {
    mResources->Release(unit);
    if (auto* base=unit.mSkirmishBase) {
        if (!base->mResources) throw std::logic_error("skirmish base has no resource manager");
        base->mResources->Release(unit);
    }
    mEvents->UnitDestroyed(unit);
    if (!mBrain->mSim || !mBrain->mSim->mRules) throw std::logic_error("missing skirmish rules");
    auto& rules=*mBrain->mSim->mRules;
    auto producers=rules.ParseCategory("MASSPRODUCTION, ENERGYPRODUCTION, FACTORY");
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) throw std::logic_error("destroyed unit has no blueprint");
    if (producers.mSet.Contains(bp->mBlueprintOrdinal)) mResources->RemoveProducer(unit);
    auto factories=rules.ParseCategory("FACTORY");
    if (factories.mSet.Contains(bp->mBlueprintOrdinal)) mResources->RemoveFactory(unit);
    if (bp->Query10()) return;
    for (auto* point:mDefensivePoints)
        if (point->mOccupied && InRange(unit,*point)) point->UnitDestroyed(unit);
}

void AiSkirmishStrategicManager::RecordResearch(const std::string& name) {
    mResources->RefreshFactoryDemand();
    mEvents->ResearchUnlocked(name);
}
} // namespace Moho
