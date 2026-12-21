#include "AiSkirmishResourceManager.h"
#include "AbilityBlueprint.h"
#include "AiFactoryDemand.h"
#include "CommandControl.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
using Manager=AiSkirmishResourceManager;

void Manager::AddFactory(Unit& unit) {
    mFactories.Insert(&unit);
    RefreshFactoryDemand();
}
void Manager::RemoveFactory(Unit& unit) {
    mFactories.Erase(&unit);
    RefreshFactoryDemand();
}
void Manager::RefreshFactoryDemand() {
    auto& energy=mBudgets.at(ECON_ENERGY)->mDemand;
    auto& mass=mBudgets.at(ECON_MASS)->mDemand;
    energy=mass=0;
    for (auto* entity:mFactories.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        auto* bp=unit->GetUnitBlueprint();
        if (!unit->mArmy || !bp) continue;
        auto& v=unit->GetAttributes().mValues;
        auto cost=AiFactoryDemand(*unit->mArmy,*bp,gpg::LoadX87(v[22]),
                                  gpg::LoadX87(v[21]),gpg::LoadX87(v[14]));
        energy+=cost.mEnergy;
        mass+=cost.mMass;
    }
}
SEconValue Manager::FactoryDemand() const {
    return {gpg::LoadX87(mBudgets.at(ECON_ENERGY)->mDemand),
            gpg::LoadX87(mBudgets.at(ECON_MASS)->mDemand),0};
}

void Manager::AddProducer(Unit& unit) {
    mProducers.Insert(&unit);
    RefreshProduction();
}
void Manager::RemoveProducer(Unit& unit) {
    mProducers.Erase(&unit);
    RefreshProduction();
}
void Manager::RefreshProduction() {
    auto& energy=mBudgets.at(ECON_ENERGY)->mProduction;
    auto& mass=mBudgets.at(ECON_MASS)->mProduction;
    energy=mass=0;
    for (auto* entity:mProducers.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit->mArmy) continue;
        auto& modifiers=unit->mArmy->mVariable.mValues17C;
        float scale=1.f+(modifiers[0]==0.f ? 0.f : modifiers[1]);
        auto& attrs=unit->GetAttributes().mValues;
        energy+=attrs[11]*scale;
        mass+=attrs[12]*scale;
        // Both conversion abilities produce mass, with different cooldown
        // floors. convertenergyid permits positive fractional cooldowns.
        if (auto* ability=FindUnitAbility(*unit,"convertenergy")) {
            auto& bp=*ability->mBlueprint;
            float seconds=bp.mCooldown>1.f ? bp.mCooldown : 1.f;
            mass+=((bp.mResource.mOnActivate.mTargetAmount*scale)/seconds)*.5f;
        }
        if (auto* ability=FindUnitAbility(*unit,"convertenergyid")) {
            auto& bp=*ability->mBlueprint;
            float seconds=bp.mCooldown>0.f ? bp.mCooldown : 1.f;
            mass+=((bp.mResource.mOnActivate.mTargetAmount*scale)/seconds)*.5f;
        }
    }
}
SEconValue Manager::Production() const {
    return {gpg::LoadX87(mBudgets.at(ECON_ENERGY)->mProduction),
            gpg::LoadX87(mBudgets.at(ECON_MASS)->mProduction),0};
}
} // namespace Moho
