#include "AiFactoryDemand.h"
#include "CategoryMap.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"

namespace Moho {
std::vector<RBlueprint*> AiFactoryOptions(SimArmy& army,const RUnitBlueprint& bp) {
    auto* sim=army.GetSim();
    auto* rules=sim ? sim->mRules : nullptr;
    if (!rules) return {};
    EntityCategory options;
    options.mHelper.mRules=rules;
    MergeCategory(options,bp.mEconomy.mBuildable*army.mVariable.mCategories[1]);
    auto& set=options.mSet;
    std::vector<RBlueprint*> result;
    for (auto pos=set.GetNext(~0u),end=set.Max();pos!=end;pos=set.GetNext(pos))
        if (auto* candidate=rules->AtOrdinal(int(pos))) result.push_back(candidate);
    return result;
}

SEconValue AiFactoryDemand(SimArmy& army,const RUnitBlueprint& bp,float massScale,
                           float energyScale,float rate) {
    float minMass=0,maxMass=0,minEnergy=0,maxEnergy=0,maxDuration=0;
    float sumMass=0,sumEnergy=0,sumDuration=0;
    int count=0;
    for (auto* option:AiFactoryOptions(army,bp)) {
        auto* rules=dynamic_cast<RRuleGameRules*>(option->mSpec);
        if (!rules) continue;
        auto* target=rules->FindUnit(RResId(option->mBlueprintId.c_str()));
        if (!target) continue;
        auto excluded=rules->ParseCategory("UPGRADEMODULE, ENGINEER");
        if (excluded.mSet.Contains(unsigned(target->mBlueprintOrdinal))) continue;
        const auto& cost=target->mEconomy;
        if (minMass==0.f || minMass>cost.mMassValue) minMass=cost.mMassValue;
        if (maxMass==0.f || cost.mMassValue>maxMass) maxMass=cost.mMassValue;
        if (minEnergy==0.f || minEnergy>cost.mEnergyValue) minEnergy=cost.mEnergyValue;
        if (maxEnergy==0.f || cost.mEnergyValue>maxEnergy) maxEnergy=cost.mEnergyValue;
        if (maxDuration==0.f || cost.mBuildTime>maxDuration) maxDuration=cost.mBuildTime;
        sumMass+=cost.mMassValue*massScale;
        sumEnergy+=cost.mEnergyValue*energyScale;
        sumDuration+=cost.mBuildTime;
        ++count;
    }

    float duration,mass,energy;
    if ((maxMass-minMass>250.f && maxMass>minMass*1.5f) ||
        (maxEnergy-minEnergy>250.f && maxEnergy>minEnergy*1.5f)) {
        duration=maxDuration/rate;
        // A wide cost spread uses the unscaled maxima of both resources.
        mass=maxMass;
        energy=maxEnergy;
    } else {
        // The original also divides by zero for an empty candidate set.
        const float average=1.f/float(count);
        duration=(average*sumDuration)/rate;
        mass=average*sumMass;
        energy=average*sumEnergy;
    }
    if (4.f>duration) duration=4.f;
    const float factor=1.f/duration;
    return {factor*energy,factor*mass,0};
}
} // namespace Moho
