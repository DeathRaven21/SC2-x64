#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstring>

namespace Moho {
bool AiSkirmishManager::Contains(Unit& unit) const {
    auto& members=mUnits.mMembers;
    auto pos=std::lower_bound(members.begin(),members.end(),&unit,EntitySetBase::Before);
    return pos!=members.end() && *pos==&unit;
}
bool AiEngineerSkirmishManager::IsEngineer(Unit& unit) const {
    if (Contains(unit)) return true;
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return false;
    const char* id=bp->mBlueprintId.c_str();
    return !std::strcmp(id,"uul0002") || !std::strcmp(id,"ucl0002") || !std::strcmp(id,"uil0002");
}
bool AiFactorySkirmishManager::IsFactory(Unit& unit) const {
    if (Contains(unit)) return true;
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return false;
    for (auto* key:{"uub0001","uub0002","uub0003","uub0011","uub0012",
                    "ucb0001","ucb0002","ucb0003","ucb0011","ucb0012",
                    "uib0001","uib0002","uib0011"})
        if (!std::strcmp(bp->mBlueprintId.c_str(),key)) return true;
    return false;
}

RRuleGameRules& AiSkirmishBaseState::Rules() const {
    if (!mBrain || !mBrain->mSim || !mBrain->mSim->mRules)
        throw std::logic_error("missing skirmish base rules");
    return *mBrain->mSim->mRules;
}

unsigned AiSkirmishBaseState::OverlappingPoints(Unit& unit) const {
    const auto& p=unit.GetPosition();
    const auto a=unit.GetUnitBlueprint()->FootprintBounds({p.x,p.z});
    unsigned found=0;
    for (auto& deposit:mMassPoints) {
        const auto& b=deposit.area;
        if (b.x0<a.x1 && a.x0<b.x1 && b.y0<a.y1 && a.y0<b.y1 &&
            b.x0<b.x1 && b.y0<b.y1 && a.x0<a.x1 && a.y0<a.y1) ++found;
    }
    return found;
}

AiSkirmishBase::AiSkirmishBase() : mState(std::make_shared<AiSkirmishBaseState>()) {}

bool AiSkirmishBase::HasFreeMassPoint() const {
    return mState->mMassBuilt+mState->mMassAllied < mState->mMassPoints.size();
}
bool AiSkirmishBase::MeetsMassTarget() const {
    const auto& s=*mState;
    return s.mMassPoints.empty() ||
        static_cast<long double>(s.mMassBuilt+s.mMassAllied)/s.mMassPoints.size()>=s.mMassTarget;
}

int AiSkirmishBase::CountFactories(const EntityCategory& filter) const {
    int count=0;
    for (auto* entity:mState->mFactories->mUnits.mMembers) {
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit || unit->IsDead()) continue;
        auto* bp=unit->GetUnitBlueprint();
        if (bp && filter.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) ++count;
    }
    return count;
}

int AiSkirmishBase::Count(Unit& unit) const {
    return Count(unit.GetUnitBlueprint()->mBlueprintId);
}
int AiSkirmishBase::Count(const std::string& id) const {
    auto it=mState->mUnitCounts.find(id);
    return it!=mState->mUnitCounts.end() ? it->second:0;
}

void AiSkirmishBase::RemoveEngineer(Unit& unit) {
    auto& s=*mState;
    --s.mEngineerCount;
    if (s.mEngineerCount<s.mEngineerLimit) s.mNeedEngineer=true;
    s.mEngineers->mUnits.Erase(&unit);
    --s.mEngineers->mCount;
}
void AiSkirmishBase::SetEngineerLimit(int value) {
    if (value>=0) mState->mEngineerLimit=value;
}
void AiSkirmishBase::RemoveFactory(Unit& unit) {
    mState->mFactories->mUnits.Erase(&unit);
}

void AiSkirmishBase::UnitDestroyed(Unit& unit) {
    auto& s=*mState;
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) throw std::logic_error("destroyed unit has no blueprint");
    auto it=s.mUnitCounts.find(bp->mBlueprintId);
    if (it!=s.mUnitCounts.end()) it->second=int(unsigned(it->second)-1u);
    else gpg::LOG_Printf("AI Skirmish Base: Removing item not added to units count table");
    if (s.mEngineers->Contains(unit)) RemoveEngineer(unit);
    if (s.mFactories->IsFactory(unit)) RemoveFactory(unit);
    auto& extractors=s.Rules().LookupCategory("MASSEXTRACTION");
    if (extractors.mSet.Contains(bp->mBlueprintOrdinal))
        s.mMassBuilt-=std::min(s.mMassBuilt,s.OverlappingPoints(unit));
    if (unit.mSkirmishItem) unit.mSkirmishItem->RemoveInstance();
    unit.mSkirmishBase=nullptr;
}
} // namespace Moho
