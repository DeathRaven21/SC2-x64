#include "AiSkirmishItem.h"
#include "AiSkirmishOrders.h"
#include "AiConstructionUtility.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include <climits>
#include "PlatoonTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cstring>

namespace Moho {
namespace {
AiSkirmishStrategicManager& Strategy(CAiBrain& brain) {
    if (auto* result=brain.GetStrategicManager()) return *result;
    throw std::logic_error("missing skirmish order manager");
}

} // namespace

void AnnounceEngineerJob(const RAiSkirmishEngineerBlueprint& bp,const Unit& unit,
                         const SimArmy& army,const Sim& sim) {
    if (bp.mAnnounceItem)
        gpg::LOG_Printf("*AI LOG: Brain %i: Current Tick %i: - Performing Engineer Task - EngineerId = %s - Task Name = %s",
                        int(army.mConstant.mIndex+1),int(sim.mTick),unit.GetBlueprintId(),bp.mBlueprintId.c_str());
}

void ReserveEngineerJob(const RAiSkirmishEngineerBlueprint& bp,Unit& unit,CAiBrain& brain) {
    auto& sim=*brain.mSim;
    const auto& costs=unit.GetAttributes().mValues;
    auto* building=sim.mConstruction ? sim.mConstruction->FindTemplate(bp.mUnitToBuild):nullptr;
    if (!building) throw std::logic_error("missing skirmish building template");
    Strategy(brain).mResources->Reserve(unit,building->mEconomy.mMassValue*costs[22],
        building->mEconomy.mEnergyValue*costs[21],bp.mSkirmishResourceType);
}

namespace {
void Engineer(AiSkirmishItem& item,const RAiSkirmishEngineerBlueprint& bp,
              Unit& unit,CAiBrain& brain) {                                   // 0x9483f0
    UnitSet one;
    one.Insert(&unit);
    auto& army=*brain.mArmy;
    AnnounceEngineerJob(bp,unit,army,*brain.mSim);
    if (bp.mPlatoonBehavior==ESKIRMISHPLATOONTASK_EngineerBuild) ReserveEngineerJob(bp,unit,brain);
    auto* platoon=army.MakePlatoon("","");
    auto* support=platoon->GetSquad(SQUADCLASS_Support);
    if (!support) support=&platoon->AddSquad(SQUADCLASS_Support,"");
    army.RemoveFromPlatoon(unit);
    support->Add(*platoon,one);
    platoon->mItem=&item;
    platoon->mSkirmishBase=Strategy(*item.mBrain).FindBase(item.mBaseName.c_str());
    platoon->mController->Select(bp.mPlatoonBehavior);
    ++item.mStarts;
    if (bp.mStartupItem) ++Strategy(brain).mStartupCount;
}

struct FactoryBudget {
    float mass,energy;
    FactoryBudget(CAiBrain& brain,const Unit& unit,ESkirmishResourceType key) {
        auto* base=unit.mSkirmishBase;
        if (!base || !base->mResources) throw std::logic_error("missing factory base budget");
        const auto& resources=*Strategy(brain).mResources;
        mass=resources.Available(key,ECON_MASS)+base->mResources->Available(key,ECON_MASS);
        energy=resources.Available(key,ECON_ENERGY)+base->mResources->Available(key,ECON_ENERGY);
    }
};

int Truncate(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value):INT_MIN;
}

bool Affordable(const RAiSkirmishFactoryBlueprint& bp,std::size_t index,
                CAiBrain& owner,Unit& unit,const FactoryBudget* budget) {
    int mass=0,energy=0;
    const auto& costs=unit.GetAttributes().mValues;
    for (const auto& entry:bp.mPlatoons[index]) {
        auto* name=entry.mUnitId.c_str();
        auto* target=owner.mSim->mRules->FindUnit(RResId(name));
        if (!target) {
            if (budget) throw std::logic_error("missing skirmish factory unit blueprint");
            gpg::LOG_Printf("AI WARNING: Could not find blueprint for unitId - %s",name);
            gpg::LOG_Printf("AI WARNING: Ai Factory Item Name = %s",bp.mBlueprintId.c_str());
            return false;
        }
        // Each type's subtotal is added to the previous integer and
        // truncated again. Rounding once for the entire list changes choices.
        float count=float(entry.mNumToBuild);
        mass=Truncate(target->mEconomy.mMassValue*count*costs[22]+float(mass));
        energy=Truncate(target->mEconomy.mEnergyValue*count*costs[21]+float(energy));
        if (budget ? !owner.CanBuild(unit,name):!unit.CanBuild(*target)) return false;
    }
    auto covers=[&](const FactoryBudget& available) {
        return available.mass>=float(mass) && available.energy>=float(energy);
    };
    return budget ? covers(*budget):covers(FactoryBudget(owner,unit,bp.mSkirmishResourceType));
}

bool CanProduce(const RAiSkirmishFactoryBlueprint& bp,CAiBrain& owner,Unit& unit) { // 0x948960
    owner.mArmy->GetEconomy();
    for (std::size_t i=0;i<bp.mPlatoons.size();++i)
        if (Affordable(bp,i,owner,unit,nullptr)) return true;
    return false;
}

void Factory(AiSkirmishItem& item,const RAiSkirmishFactoryBlueprint& bp,
             Unit& unit,CAiBrain& brain) {                                    // 0x948cb0
    auto& owner=*item.mBrain;
    owner.mArmy->GetEconomy();
    FactoryBudget budget(brain,unit,bp.mSkirmishResourceType);
    std::vector<unsigned> choices;
    for (unsigned i=0;i<bp.mPlatoons.size();++i)
        if (Affordable(bp,i,owner,unit,&budget)) choices.push_back(i);
    if (choices.empty()) {
        gpg::LOG_Printf("*AI DEBUG: Could not build a unit from a factory");
        return;
    }
    if (bp.mAnnounceItem)
        gpg::LOG_Printf("*AI LOG: Brain %i: Tick Number %i: - Performing Factory Task: %s",
                        int(brain.mArmy->mConstant.mIndex+1),int(brain.mSim->mTick),bp.mBlueprintId.c_str());
    auto* rng=brain.mSim->mRandom;
    if (!rng) throw std::logic_error("missing factory random stream");
    unsigned slot=rng->mTwister.Integer(0,unsigned(choices.size()));
    // 0x9490a2 indexes the outer list with the random slot for the loop
    // limit, then 0x9490f7 applies the filtered index to fetch each order.
    auto count=bp.mPlatoons[slot].size();
    const auto& selected=bp.mPlatoons[choices[slot]];
    if (count>selected.size()) throw std::logic_error("short skirmish factory order list");
    for (std::size_t i=0;i<count;++i)
        brain.BuildUnit(unit,selected[i].mUnitId.c_str(),selected[i].mNumToBuild);
    ++item.mStarts;
}
} // namespace

bool AiSkirmishItem::CanApply(Unit& unit) {
    if (mActions) return mActions->CanApply(unit);
    if (auto* bp=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mBlueprint)) {
        for (const auto& id:bp->mBuilderIds)                                 // 0x948310
            if (!std::strcmp(id.c_str(),unit.GetBlueprintId())) return true;
        return false;
    }
    if (auto* bp=dynamic_cast<const RAiSkirmishFactoryBlueprint*>(mBlueprint))
        return CanProduce(*bp,*mBrain,unit);
    return true;                                                             // 0x947740
}

void AiSkirmishItem::Apply(Unit& unit,CAiBrain& brain) {
    if (mActions) return mActions->Apply(unit,brain);
    if (auto* bp=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mBlueprint))
        return Engineer(*this,*bp,unit,brain);
    if (auto* bp=dynamic_cast<const RAiSkirmishFactoryBlueprint*>(mBlueprint))
        return Factory(*this,*bp,unit,brain);
} // 0x947750
} // namespace Moho
