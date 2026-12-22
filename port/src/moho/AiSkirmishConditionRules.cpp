#include "AiSkirmishConditions.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiFactoryDemand.h"
#include "AiConstructionUtility.h"
#include "gpg/Str.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "LuaDiagnostic.h"
#include "SkirmishBlueprint.h"
#include "AiSkirmishStrategicManager.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <climits>
#include <stdexcept>

namespace Moho {
namespace {
int Truncate(float value) {
    return value>=-2147483648.f && value<2147483648.f ? int(value):INT_MIN;
}

const SEconValue& Stored(CAiBrain& brain) {
    auto* economy=brain.mArmy ? brain.mArmy->GetEconomy():nullptr;
    if (!economy) throw std::logic_error("missing skirmish economy");
    return economy->mTotals.mValues[0];
}

SEconValue Cost(const RUnitBlueprint& bp,Unit* builder) {
    SEconValue cost{bp.mEconomy.mEnergyValue,bp.mEconomy.mMassValue};
    if (builder && !builder->IsDead()) {
        cost.mEnergy*=builder->GetAttributes().mValues[21];
        cost.mMass*=builder->GetAttributes().mValues[22];
    }
    return cost;
}

AiSkirmishStrategicManager& Strategy(CAiBrain& brain) {
    if (auto* manager=brain.GetStrategicManager()) return *manager;
    throw std::logic_error("missing skirmish strategic manager");
}

AiSkirmishBase& Base(CAiBrain& brain,const std::string& name) {
    if (auto* base=Strategy(brain).FindBase(name.c_str())) return *base;
    throw std::logic_error("missing skirmish base");
}

float Available(const AiSkirmishStrategicManager& strategy,const AiSkirmishBase* base,
                ESkirmishResourceType key,EEconResource resource) {
    auto value=strategy.mResources->Available(key,resource);
    if (base && base->mResources) value+=base->mResources->Available(key,resource);
    return value;
}

// The default token iterator at 0x92d080 skips spaces and punctuation.
// The game's CRT uses the C locale for these ASCII blueprint IDs.
bool Delimiter(unsigned char c) {
    return (9<=c && c<=13) || (32<=c && c<=47) || (58<=c && c<=64) ||
           (91<=c && c<=96) || (123<=c && c<=126);
}
int CountIds(const AiSkirmishBase& base,const std::string& ids) {
    unsigned count=0;
    std::size_t pos=0;
    std::string token;
    while (NextConditionUnitId(ids,pos,token)) count+=unsigned(base.Count(token));
    return int(count);
}

AiSkirmishGlobalUtility& Global(CAiBrain& brain) {
    if (!brain.mSim || !brain.mSim->mSkirmish) throw std::logic_error("missing global AI settings");
    return *brain.mSim->mSkirmish;
}
} // namespace

bool NextConditionUnitId(const std::string& ids,std::size_t& offset,std::string& token) { // 0x92d610
    while (offset<ids.size() && Delimiter(ids[offset])) ++offset;
    auto first=offset;
    while (offset<ids.size() && !Delimiter(ids[offset])) ++offset;
    token.assign(ids,first,offset-first);
    return offset!=first;
}

long double AiSkirmishStrategicManager::UnitCapRatio() const {
    auto& army=*mBrain->mArmy;
    auto cap=army.UnitCap();
    return static_cast<long double>(army.UnitCapUsed())/cap;
}

bool Unit::CanBuildUpgradeModule(const std::string& name) const {
    auto key=gpg::STR_ToLower(name.c_str());
    for (const auto& upgrade:mUnitVariable.mUpgrades)
        if (gpg::STR_ToLower(upgrade.mName.c_str())==key) return !upgrade.mUnknown00;
    return false;
}

bool AiSkirmishConditionStatus::EvaluateRule(CAiBrain& brain,Unit* unit) const {
    const auto& rule=mSpec;
    const auto i=rule.mConditionIntegerOne;
    const auto f=rule.mConditionFloat;
    const auto expect=rule.mConditionBool;
    const auto& name=rule.mConditionStringOne;
    const auto& category=rule.mConditionCategoryOne;
    switch (mType) {
        case SKIRMISHCONDITION_MassGreaterThanOrEqual: return Stored(brain).mMass>=f;
        case SKIRMISHCONDITION_MassLessThan: return Stored(brain).mMass<f;
        case SKIRMISHCONDITION_EnergyGreaterThanOrEqual: return Stored(brain).mEnergy>=f;
        case SKIRMISHCONDITION_EnergyLessThan: return Stored(brain).mEnergy<f;
        case SKIRMISHCONDITION_CanAffordUnit:
        case SKIRMISHCONDITION_NotCloseToAffordingUnit: {
            const float mass=Stored(brain).mMass;
            const float energy=Stored(brain).mEnergy;
            auto* bp=brain.mSim->mRules->FindUnit(RResId(name.c_str()));
            if (!bp) return false;
            auto required=Cost(*bp,unit);
            if (mType==SKIRMISHCONDITION_CanAffordUnit)
                return energy>=required.mEnergy && mass>=required.mMass;
            // 0x928ec9 converts to signed int, then back to float before scaling.
            auto factor=float(Truncate(f));
            return required.mEnergy*factor>energy || required.mMass*factor>mass;
        }
        case SKIRMISHCONDITION_MassStorageTypeGreaterThan:
        case SKIRMISHCONDITION_EnergyStorageTypeGreaterThan:
        case SKIRMISHCONDITION_MassStorageTypeLessThan:
        case SKIRMISHCONDITION_EnergyStorageTypeLessThan: {
            ESkirmishResourceType key=ESKIRMISHRES_Slush;
            SKIRMISH_RegisterEnums();
            LuaSetEnum(brain.mSim->mLua,gpg::REF_MakeDynamic(&key),name.c_str());
            auto& strategy=Strategy(brain);
            auto resource=mType==SKIRMISHCONDITION_MassStorageTypeGreaterThan ||
                          mType==SKIRMISHCONDITION_MassStorageTypeLessThan ? ECON_MASS:ECON_ENERGY;
            auto value=Available(strategy,strategy.FindBase(mBase.c_str()),key,resource);
            return mType==SKIRMISHCONDITION_MassStorageTypeGreaterThan ||
                   mType==SKIRMISHCONDITION_EnergyStorageTypeGreaterThan ? value>f:value<f;
        }
        case SKIRMISHCONDITION_UnitCapRatioGreaterThanOrEqual:
            return Strategy(brain).UnitCapRatio()>=f;
        case SKIRMISHCONDITION_UnitCapRatioLessThan:
            return Strategy(brain).UnitCapRatio()<f;
        case SKIRMISHCONDITION_CategoryGreaterThanOrEqual:
        case SKIRMISHCONDITION_CategoryLessThan: {
            if (rule.mConditionCategoryStringOne.empty()) return false;
            auto beingBuilt=brain.mArmy->GetStats()->GetBlueprintStat("Units_BeingBuilt",category);
            auto active=brain.mArmy->GetStats()->GetBlueprintStat("Units_Active",category);
            auto count=Truncate(beingBuilt+active);
            return mType==SKIRMISHCONDITION_CategoryLessThan ? count<i:count>=i;
        }
        case SKIRMISHCONDITION_ReclaimableMassAroundBase:
        case SKIRMISHCONDITION_BaseStructuresMassValueGreaterThanOrEqual:
        case SKIRMISHCONDITION_UnfinishedStructuresAroundBase:
        case SKIRMISHCONDITION_BaseEnemyUnitsInRangeGreaterThan:
        case SKIRMISHCONDITION_BaseFriendlyUnitsNearbyGreaterThan:
        case SKIRMISHCONDITION_BaseFriendlyUnitsNearbyLessThan:
        case SKIRMISHCONDITION_BasePoolUnitsLessThan:
        case SKIRMISHCONDITION_BasePoolUnitsGreaterThan:
        case SKIRMISHCONDITION_BasePoolUnitRatioLessThan:
            return EvaluateArea(brain,unit);
        case SKIRMISHCONDITION_BaseFactoriesGreaterThanOrEqual:
        case SKIRMISHCONDITION_BaseFactoriesLessThan:
        case SKIRMISHCONDITION_BaseFactoriesRatioGreaterThanOrEqual: {
            if (rule.mConditionCategoryStringOne.empty()) return false;
            auto& base=Base(brain,mBase);
            if (mType==SKIRMISHCONDITION_BaseFactoriesRatioGreaterThanOrEqual &&
                rule.mConditionCategoryStringTwo.empty()) return false;
            auto count=base.CountFactories(category);
            if (mType==SKIRMISHCONDITION_BaseFactoriesLessThan) return count<i;
            if (mType==SKIRMISHCONDITION_BaseFactoriesGreaterThanOrEqual) return count>=i;
            auto divisor=base.CountFactories(rule.mConditionCategoryTwo);
            // 0x92918c uses signed integer division before conversion to float.
            return divisor<=0 || float(count/divisor)>=f;
        }
        case SKIRMISHCONDITION_BaseIsNaval: return Base(brain,mBase).mState->mNaval;
        case SKIRMISHCONDITION_BaseNeedsExpansionEngineer:
            return Strategy(brain).BaseNeedingEngineer()!=nullptr;
        case SKIRMISHCONDITION_BaseNeedsDefenses:
            return Strategy(brain).BaseNeedingDefenses()!=nullptr;
        case SKIRMISHCONDITION_AllBasesMassBuilt: return !Strategy(brain).HasFreeMassPoint();
        case SKIRMISHCONDITION_TestFlag: return Strategy(brain).TestFlag(name);
        case SKIRMISHCONDITION_NeedScouting: return Strategy(brain).NeedScouting(unsigned(i));
        case SKIRMISHCONDITION_FactoryCanBuildUpgradeModule:
            return unit && !unit->IsDead() && unit->CanBuildUpgradeModule(name);
        case SKIRMISHCONDITION_EngineerBlueprintPositionQuery: {
            auto* engineer=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mItem);
            return engineer && unit && !unit->IsDead() && Base(brain,mBase).CanPlace(*unit,*engineer);
        }
        case SKIRMISHCONDITION_EngineerBlueprintDefensiveQuery: {
            auto* engineer=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mItem);
            return engineer && Strategy(brain).CanPlaceDefense(*engineer);
        }
        case SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainMass:
        case SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainEnergy: {
            auto* engineer=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mItem);
            if (!engineer || !unit || !unit->mArmy || !brain.mArmy || !brain.mSim ||
                !brain.mSim->mConstruction || !brain.mSim->mRules) return false;
            auto id=brain.mSim->mConstruction->BuildingId(engineer->mUnitToBuild,unsigned(unit->mArmy->mVariable.mFaction));
            auto* bp=brain.mSim->mRules->FindUnit(RResId(id.c_str()));
            if (!bp) return false;
            // The prospective factory has no upgrades or temporary multipliers.
            auto estimate=AiFactoryDemand(*brain.mArmy,*bp,1.f,1.f,1.f);
            auto& budgets=*Strategy(brain).mResources;
            auto demand=budgets.FactoryDemand();
            auto production=budgets.Production();
            auto resource=mType==SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainMass
                          ? ECON_MASS:ECON_ENERGY;
            return production[resource]>(demand[resource]+estimate[resource])*f;
        }
        case SKIRMISHCONDITION_EngineerBlueprintCanAfford:
        case SKIRMISHCONDITION_BaseCanAffordUnit: {
            if (!mItem) return false;
            const bool byTemplate=mType==SKIRMISHCONDITION_EngineerBlueprintCanAfford;
            RUnitBlueprint* bp=nullptr;
            if (byTemplate) {
                auto* engineer=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mItem);
                if (!engineer || !brain.mSim || !brain.mSim->mConstruction) return false;
                bp=brain.mSim->mConstruction->FindTemplate(engineer->mUnitToBuild);
            }
            auto key=mItem->mSkirmishResourceType;
            auto& strategy=Strategy(brain);
            auto& base=Base(brain,mBase);
            auto mass=Available(strategy,&base,key,ECON_MASS);
            auto energy=Available(strategy,&base,key,ECON_ENERGY);
            if (!byTemplate) bp=brain.mSim->mRules->FindUnit(RResId(name.c_str()));
            if (!bp) return false;
            auto required=Cost(*bp,unit);
            return energy>=required.mEnergy && mass>=required.mMass;
        }
        case SKIRMISHCONDITION_BaseUnitIdGreaterThanOrEqual:
        case SKIRMISHCONDITION_BaseUnitIdLessThan: {
            auto count=CountIds(Base(brain,mBase),name);
            return mType==SKIRMISHCONDITION_BaseUnitIdLessThan ? count<i:count>=i;
        }
        case SKIRMISHCONDITION_BaseEngineerCountGreaterThan:
            return Base(brain,mBase).mState->mEngineerCount>i;
        case SKIRMISHCONDITION_BaseEngineerCountLessThan:
            return Base(brain,mBase).mState->mEngineerCount<i;
        case SKIRMISHCONDITION_BaseNeedsEngineerBuilt: {
            auto& state=*Base(brain,mBase).mState;
            return (state.mEngineerCount<state.mEngineerLimit)==expect;
        }
        case SKIRMISHCONDITION_BaseNeedsMassExtractor:
            return Base(brain,mBase).HasFreeMassPoint()==expect;
        case SKIRMISHCONDITION_TargetBrainCategoryGreaterThanOrEqual:
        case SKIRMISHCONDITION_TargetBrainCategoryLessThan:
        case SKIRMISHCONDITION_BaseNeedsEngineer:
            // These three jump-table slots lead directly to the return at 0x92aed8.
            return false;
        case SKIRMISHCONDITION_BaseThreatGreaterThan:
        case SKIRMISHCONDITION_BaseThreatLessThan:
        case SKIRMISHCONDITION_TargetBrainThreatGreaterThan:
        case SKIRMISHCONDITION_TargetBrainThreatLessThan: {
            bool target=mType==SKIRMISHCONDITION_TargetBrainThreatGreaterThan ||
                        mType==SKIRMISHCONDITION_TargetBrainThreatLessThan;
            if (target && !brain.mCurrentEnemy) return false;
            auto center=Base(brain,mBase).mPosition;
            auto* map=brain.mArmy->GetInfluenceMap();
            if (!map) throw std::logic_error("missing skirmish influence map");
            SIM_RegisterEnums();
            EThreatType type=THREATTYPE_Overall;
            LuaSetEnum(brain.mSim->mLua,gpg::REF_MakeDynamic(&type),name.c_str());
            const auto& other=rule.mConditionStringTwo;
            if (target) {
                int army=int(brain.mCurrentEnemy->mConstant.mIndex);
                auto value=map->ThreatAt(center,50,true,type,army);
                if (!other.empty()) {
                    EThreatType second=THREATTYPE_Overall;
                    LuaSetEnum(brain.mSim->mLua,gpg::REF_MakeDynamic(&second),other.c_str());
                    value=std::int16_t(value+map->ThreatAt(center,50,true,second,army));
                }
                return mType==SKIRMISHCONDITION_TargetBrainThreatGreaterThan ?
                       value>std::int16_t(i):value<std::int16_t(i);
            }
            EAlliance side=ALLIANCE_Enemy;
            LuaSetEnum(brain.mSim->mLua,gpg::REF_MakeDynamic(&side),other.c_str());
            auto value=map->ThreatAt(center,i,true,type,side);
            // 0x929d7d compares AX, DI. 0x929c5d widens the threat to a signed int.
            return mType==SKIRMISHCONDITION_BaseThreatGreaterThan ?
                   value>std::int16_t(rule.mConditionIntegerTwo):value<rule.mConditionIntegerTwo;
        }
        case SKIRMISHCONDITION_UnitFactionCheck:
            return unit && unit->mArmy && unsigned(unit->mArmy->mVariable.mFaction)==unsigned(i)-1;
        case SKIRMISHCONDITION_UnitBuildCheck: {
            auto* bp=brain.mSim->mRules->FindUnit(RResId(name.c_str()));
            return bool(unit && bp && unit->CanBuild(*bp))==expect;
        }
        case SKIRMISHCONDITION_BuilderIsNotInCategory: {
            if (rule.mConditionCategoryStringOne.empty() || !unit || unit->IsDead()) return false;
            auto* bp=unit->GetUnitBlueprint();
            return bp && !category.mSet.Contains(unsigned(bp->mBlueprintOrdinal)); // 0x761e10
        }
        case SKIRMISHCONDITION_LessEnergyIncomeThanDrain:
        case SKIRMISHCONDITION_LessMassIncomeThanDrain: {
            auto& resources=*Strategy(brain).mResources;
            auto resource=mType==SKIRMISHCONDITION_LessEnergyIncomeThanDrain ? ECON_ENERGY:ECON_MASS;
            auto demand=resources.FactoryDemand();
            return f*demand[resource]>resources.Production()[resource];
        }
        case SKIRMISHCONDITION_IsSkirmishLandMap: return Global(brain).mLandMap;
        case SKIRMISHCONDITION_NotSkirmishLandMap: return !Global(brain).mLandMap;
        case SKIRMISHCONDITION_IsSkirmishAmphibiousMap: return Global(brain).mAmphibiousMap;
        case SKIRMISHCONDITION_NotSkirmishAmphibiousMap: return !Global(brain).mAmphibiousMap;
        case SKIRMISHCONDITION_ResearchRequired: return Global(brain).mResearchRequired==expect;
        case SKIRMISHCONDITION_FogOfWarEnabled: return Global(brain).mFogOfWar;
        case SKIRMISHCONDITION_NeedRadar: return Strategy(brain).mNeedRadar;
        case SKIRMISHCONDITION_HasResearch: return brain.mArmy->HasResearchedTechnology(name) && expect;
        case SKIRMISHCONDITION_DifficultyLevelEqualTo: return Strategy(brain).mDifficulty==i;
        case SKIRMISHCONDITION_NoRushTimeLessThan: return brain.mArmy->GetNoRushTicks()<int(unsigned(i)*10);
        case SKIRMISHCONDITION_NoRushTimeGreaterThanOrEqual:
            return brain.mArmy->GetNoRushTicks()>=int(unsigned(i)*10);
        default: return false;
    }
}
} // namespace Moho
