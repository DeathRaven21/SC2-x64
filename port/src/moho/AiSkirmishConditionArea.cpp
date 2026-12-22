#include "AiSkirmishConditions.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "BuildOccupancy.h"
#include "CommandPath.h"
#include "NavigationGoal.h"
#include "Prop.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
void CPlatoon::Select(ESquadClass squad,const EntityCategory& filter,int limit,UnitSet& result) const {
    if (auto* selected=GetSquad(squad)) selected->Select(filter,limit,result);
}

int CPlatoon::CountUnitsNear(const EntityCategory& filter,const gpg::Vector3& center,float radius) const {
    UnitSet selected;
    Select(SQUADCLASS_Unassigned,filter,1000,selected);
    int count=0;
    for (auto* entity:selected.mMembers) {
        auto* u=entity ? entity->AsUnit():nullptr;
        if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt()) continue;
        auto& pos=u->GetPosition();
        float x=pos.x-center.x,z=pos.z-center.z;
        if (z*z+x*x<radius*radius) ++count;
    }
    return count;
}

namespace {
float LiveStructureMass(const CommandUnits& selected) {
    float total=0;
    for (auto* entity:selected.mMembers) {
        auto* u=entity ? entity->AsUnit():nullptr;
        if (u && !u->IsDead()) total+=u->GetUnitBlueprint()->mEconomy.mMassValue;
    }
    return total;
}
} // namespace

float AiSkirmishStrategicManager::StructureMass(const gpg::Vector3& center,float radius,
                                                EAlliance alliance) const {
    auto structures=mBrain->mSim->mRules->ParseCategory("STRUCTURE");
    return LiveStructureMass(mBrain->GetUnitsAroundPoint(structures,center,radius,alliance));
}

float AiSkirmishStrategicManager::ArmyStructureMass(const gpg::Vector3& center,float radius,
                                                    unsigned armyIndex) const {
    auto structures=mBrain->mSim->mRules->ParseCategory("STRUCTURE");
    return LiveStructureMass(mBrain->GetArmyUnitsAroundPoint(structures,center,radius,armyIndex));
}

bool AiSkirmishConditionStatus::EvaluateArea(CAiBrain& brain,Unit* unit) const {
    const auto& c=mSpec.mConditionCategoryOne;
    const auto& c2=mSpec.mConditionCategoryTwo;
    const auto hasSecond=!mSpec.mConditionCategoryStringTwo.empty();
    const auto i=mSpec.mConditionIntegerOne;
    const auto f=mSpec.mConditionFloat;
    const auto complete=mSpec.mConditionBool;
    if (mType!=SKIRMISHCONDITION_BaseStructuresMassValueGreaterThanOrEqual &&
        mType!=SKIRMISHCONDITION_ReclaimableMassAroundBase &&
        mSpec.mConditionCategoryStringOne.empty()) return false;
    auto* strategy=brain.GetStrategicManager();
    auto* base=strategy ? strategy->FindBase(mBase.c_str()):nullptr;
    if (!base) return false;
    const auto position=base->mPosition;
    const auto radius=base->mState->mRadius;
    if (mType==SKIRMISHCONDITION_ReclaimableMassAroundBase) {                   // 0x92a70e
        auto* sim=brain.mSim;
        if (!sim || !sim->mOccupancy) return false;
        // 0x92a762 compares the owned string's data address to the INITIAL
        // literal. Neither inline nor allocated strings alias that address.
        const float r=.5f*radius;
        auto area=SpatialArea::FromRect(gpg::Rect2f{position.x-r,position.z-r,position.x+r,position.z+r});
        gpg::fastvector_n<Entity*,20> hits;
        sim->mOccupancy->QueryArea(area,0x200,hits);
        auto type=sim->mWaterChecks ? PMT_Land_Medium_Water_Surface:PMT_Land_Medium;
        for (auto* e:hits) {
            auto* prop=e ? e->AsProp():nullptr;
            if (!prop || 0.f>=prop->mReclaimMass) continue;
            if (PathConnected(*sim,type,TruncatedCell(position),TruncatedCell(prop->mVariable.mTransform28.position)))
                return true;
        }
        return false;
    }
    if (!brain.mArmy) return false;
    switch (mType) {
        case SKIRMISHCONDITION_BaseStructuresMassValueGreaterThanOrEqual:
            return strategy->StructureMass(position,radius,ALLIANCE_Ally)>=f;
        case SKIRMISHCONDITION_UnfinishedStructuresAroundBase: {
            if (!unit || unit->IsDead()) return false;
            auto selected=brain.GetArmyUnitsAroundPoint(c,unit->GetPosition(),radius,brain.mArmy->mConstant.mIndex);
            for (auto* e:selected.mMembers) {
                auto* u=e ? e->AsUnit():nullptr;
                if (u && !u->IsDead() && u->IsBeingBuilt() && !u->HasState(54)) return true;
            }
            return false;
        }
        case SKIRMISHCONDITION_BaseEnemyUnitsInRangeGreaterThan:
            return brain.CountAllianceUnits(c,position,f,complete,ALLIANCE_Enemy)>i;
        case SKIRMISHCONDITION_BaseFriendlyUnitsNearbyGreaterThan:
        case SKIRMISHCONDITION_BaseFriendlyUnitsNearbyLessThan: {
            float distance=f>0 ? f:radius;
            int count=brain.CountAllianceUnits(c,position,distance,complete,ALLIANCE_Ally);
            if (mType==SKIRMISHCONDITION_BaseFriendlyUnitsNearbyLessThan) return count<i;
            if (hasSecond && mSpec.mConditionIntegerTwo>0) {
                auto second=brain.CountAllianceUnits(c2,position,distance,complete,ALLIANCE_Ally);
                count=int(unsigned(count)+unsigned(second)*unsigned(mSpec.mConditionIntegerTwo));
            }
            return count>i;
        }
        case SKIRMISHCONDITION_BasePoolUnitsLessThan:
        case SKIRMISHCONDITION_BasePoolUnitsGreaterThan:
        case SKIRMISHCONDITION_BasePoolUnitRatioLessThan: {
            auto* pool=brain.mArmy->FindPlatoon("ArmyPool");
            if (!pool || (mType==SKIRMISHCONDITION_BasePoolUnitRatioLessThan && !hasSecond)) return false;
            int count=pool->CountUnitsNear(c,position,radius);
            if (mType==SKIRMISHCONDITION_BasePoolUnitsLessThan) return count<i;
            if (mType==SKIRMISHCONDITION_BasePoolUnitsGreaterThan) return count>i;
            int denominator=pool->CountUnitsNear(c2,position,radius);
            return denominator && float(count)/float(denominator)<f;
        }
        default: return false;
    }
}
} // namespace Moho
