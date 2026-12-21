#include "AiSkirmishSpending.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishItem.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include "gpg/Log.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
using Budget=AiSkirmishResourceManager;
constexpr auto All=ESKIRMISHRES_All;

Budget& Resources(AiSkirmishBase* base) {
    if (!base || !base->mResources) throw std::logic_error("skirmish base has no resource manager");
    return *base->mResources;
}

template<class Method>
void Apply(AiSkirmishSpending& manager,Method fn,ESkirmishResourceType type,
           EEconResource resource,float value) {
    ((*manager.mResources).*fn)(type,resource,value);
    for (const auto& entry:manager.mBases)
        (Resources(entry.second).*fn)(type,resource,value);
}
} // namespace

AiSkirmishSpending::AiSkirmishSpending(CAiBrain& brain,Sim& sim)
    : mBrain(&brain),mResources(std::make_unique<AiSkirmishResourceManager>(sim)) {}

void AiSkirmishSpending::ApplyPlan(const RAiSkirmishArchetypeBlueprint& plan) {
    for (const auto& item:plan.mEconomyPlan) {
        if (item.mResourceType==All) continue;
        mResources->AddType(item.mResourceType,ECON_MASS,item.mMassPercent,item.mMassCap);
        mResources->AddType(item.mResourceType,ECON_ENERGY,item.mEnergyPercent,item.mEnergyCap);
    }
}

AiSkirmishBase* AiSkirmishSpending::FindBase(const char* name) const {
    auto it=mBases.find(name);
    return it==mBases.end() ? nullptr : it->second;
}

bool AiSkirmishSpending::HasBaseAt(const gpg::Vector3& point) const {
    for (auto& [name,base]:mBases)
        if (draw::CompareVectorBytes(base->mPosition,point)==0) return true;
    return false;
}

const SEconValue& AiSkirmishSpending::Stored() const {
    auto* army=mBrain ? mBrain->mArmy : nullptr;
    auto* economy=army ? army->GetEconomy() : nullptr;
    if (!economy) throw std::logic_error("skirmish planner has no army economy");
    return economy->mTotals.mValues[0];
}

void AiSkirmishSpending::GiveRemainder(AiSkirmishBase* target) {
    float mass=0,energy=0;
    for (auto& [name,base]:mBases) {
        mass+=Resources(base).Available(All,ECON_MASS);
        energy+=Resources(base).Available(All,ECON_ENERGY);
    }
    mass=Stored().mMass-mass;
    energy=Stored().mEnergy-energy;
    auto& dest=target ? Resources(target) : *mResources;
    if (mass>=0.f) {
        gpg::LOG_Printf("Giving Mass to Base - %6.2f",mass);
        dest.Distribute(gpg::LoadX87(mass),ECON_MASS);
    }
    if (energy>=0.f) {
        gpg::LOG_Printf("Giving Energy to Base - %6.2f",energy);
        dest.Distribute(gpg::LoadX87(energy),ECON_ENERGY);
    }
}

void AiSkirmishSpending::RecordIncome(const SEconValue& income) {
    float assigned=0;
    for (auto& [name,base]:mBases) {
        assigned+=base->mIncomeWeight;
        Resources(base).Distribute(income.mMass*base->mIncomeWeight,ECON_MASS);
        Resources(base).Distribute(base->mIncomeWeight*income.mEnergy,ECON_ENERGY);
    }
    mResources->Distribute(income.mMass-income.mMass*assigned,ECON_MASS);
    mResources->Distribute(income.mEnergy-income.mEnergy*assigned,ECON_ENERGY);
    mResources->Reconcile(gpg::LoadX87(Stored().mMass),ECON_MASS);
    mResources->Reconcile(gpg::LoadX87(Stored().mEnergy),ECON_ENERGY);
    mResources->FillCaps(ECON_MASS);
    mResources->FillCaps(ECON_ENERGY);
}

void AiSkirmishSpending::Record(Unit& unit,const SEconValue& cost) {
    auto* base=unit.mSkirmishBase;
    if (!base) return;
    auto* item=unit.mSkirmishItem;
    auto type=item && item->mBlueprint ? item->mBlueprint->mSkirmishResourceType : All;
    // Charge the base first, then the strategic budget. Only the latter
    // carries an unpaid remainder as a negative slush balance.
    for (auto r:{ECON_MASS,ECON_ENERGY}) {
        float rest=cost[r]-Resources(base).Spend(gpg::LoadX87(cost[r]),type,r);
        if (rest>0.f) {
            rest-=mResources->Spend(gpg::LoadX87(rest),type,r);
            if (rest>0.f) mResources->DebitSlush(rest,r);
        }
    }
}

void AiSkirmishSpending::AdjustPercent(Type t,Resource r,float value) {
    Apply(*this,&Budget::AdjustPercent,t,r,value);
}
void AiSkirmishSpending::SetPercentFromCap(Type t,Resource r,float value) {
    Apply(*this,&Budget::SetPercentFromCap,t,r,value);
}
void AiSkirmishSpending::SetPercent(Type t,Resource r,float value) {
    Apply(*this,&Budget::SetPercent,t,r,value);
}
void AiSkirmishSpending::SetCap(Type t,Resource r,float value) {
    Apply(*this,&Budget::SetCap,t,r,value);
}

void AiSkirmishSpending::AdjustWeight(const char* name,float delta) {
    auto* selected=FindBase(name);
    if (!selected) return;
    float weight=0;
    for (auto& [key,base]:mBases) weight+=base->mIncomeWeight;
    // The overflow branch replaces the selected weight with the unassigned
    // fraction, even though its old weight was included in the sum.
    if (weight+delta>1.f) selected->mIncomeWeight=1.f-weight;
    else selected->mIncomeWeight+=delta;
}

void AiSkirmishSpending::PrintResourceData() const {
    gpg::LOG_Printf("*AI DEBUG: ========= Strategic Manager ========");
    mResources->PrintResourceData();
}

bool AiSkirmishSpending::MatchesEconomy(float tolerance) const {
    auto mass=mResources->Available(All,ECON_MASS)+mResources->Reserved(ECON_MASS);
    auto energy=mResources->Available(All,ECON_ENERGY)+mResources->Reserved(ECON_ENERGY);
    auto storedMass=Stored().mMass;
    auto storedEnergy=Stored().mEnergy;
    return !(std::fabs(mass-storedMass)>tolerance || std::fabs(energy-storedEnergy)>tolerance);
}
} // namespace Moho
