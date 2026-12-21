#include "BuildTaskHelper.h"
#include "CommandQueue.h"
#include "CUnitCommand.h"
#include "EntityScript.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "SimResources.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitConstruction.h"
#include "UnitTerrain.h"
#include <stdexcept>

namespace Moho {
namespace {
constexpr auto Building=1ll<<UNITSTATE_Building;
constexpr auto BeingRepaired=1ll<<UNITSTATE_BeingRepaired;
constexpr auto Engineer=1ll<<UNITSTATE_HasEngineerBuilding;

float BuildTime(Unit& builder,Unit& target) {
    const auto& excluded=builder.GetUnitBlueprint()->mBuild.mExcludedBuildModifiers;
    auto& bp=*target.GetUnitBlueprint();
    float time=bp.mEconomy.mBuildTime;
    float scale=builder.GetAttributes().mValues[23];
    if (!excluded.mSet.Contains(unsigned(bp.mBlueprintOrdinal)) && scale>0) time*=scale;
    return time;
}

void Progress(Unit& builder,Unit& target,float before,float after) {
    // A single step can cross more than one threshold. Both scripts run once.
    if ((before<.25f && after>=.25f) || (before<.5f && after>=.5f) ||
        (before<.75f && after>=.75f)) {
        ScopedWeakPtr<Unit> alive(&target);
        NotifyBuildProgress(builder,"OnBuildProgress",&target,before,after);
        if (alive.Get()) NotifyBuildProgress(target,"OnBeingBuiltProgress",&builder,before,after);
    }
}

void Failed(Unit& builder,ScopedWeakPtr<Unit>& target,bool removeUpgrade) {
    CallEntityMethod(builder,"OnFailedToBuild");
    if (target.Get() && target.Get()->HasCategory("UPGRADEMODULE")) {
        builder.SetUpgrade(target.Get()->GetBlueprintId(),false);
        if (removeUpgrade) NotifyBuildUnit(builder,"OnRemoveUnitUpgrade",target.Get());
    }
    if (target.Get()) CallEntityMethod(*target.Get(),"OnFailedToBeBuilt");
}
} // namespace

void Unit::SetBuildTarget(Entity* target) {
    mBuildTarget.Set(target);
    if (mBuildTarget.Get()) CallEntityMethod(*this,"OnAssignedFocusEntity");
    mUnknown9B2=true;
}

float BuildAssistPower(float base,int exponent) {
    unsigned n=exponent<0 ? 0u-unsigned(exponent) : unsigned(exponent);
    float result=1;
    for (;;) {
        if (n&1) result*=base;
        n>>=1;
        if (!n) break;
        base*=base;
    }
    return exponent<0 ? 1.f/result : result;
}

CBuildTaskHelper::CBuildTaskHelper(Unit& unit,const char* mode)
    :mUnit(&unit),mSim(unit.mSim),mMode(mode) {}

CBuildTaskHelper::~CBuildTaskHelper() {
    if (!mUnit) return;
    Stop(false);
    mUnit->mUnitVariable.mUnknown2C[3]=0;
}

bool CBuildTaskHelper::HasLiveTarget() const {
    auto* target=mTarget.Get();
    return target && !target->IsDead();
}

bool CBuildTaskHelper::Fits(const RUnitBlueprint& bp,const gpg::Rect2i& area) const {
    switch (bp.mPhysics.mBuildRestriction) {
    case RULEUBR_OnMassDeposit: return mSim->mResources->Fits(RESTYPE_Mass,area);
    case RULEUBR_OnHydrocarbonDeposit: return mSim->mResources->Fits(RESTYPE_Hydrocarbon,area);
    default: return true;
    }
}

void CBuildTaskHelper::Stop(bool success) {
    if (mActive && !mUnit->IsDead()) {
        if (success) mUnit->AwardExperience(1);
        else Failed(*mUnit,mTarget,true);
        NotifyBuildUnit(*mUnit,"OnStopBuild",mTarget.Get(),mMode.c_str());
    }
    if (mTarget.Get() && !mUnit->HasCategory("INSIGNIFICANTUNIT"))
        mTarget.Get()->mUnitVariable.mUnknown20&=~Engineer;
    mUnit->SetBuildTarget(nullptr);
    mTarget.Set(nullptr);
    mActive=false;
}

void CBuildTaskHelper::Start(Unit* target) {
    if (!target || mTarget.Get()==target) return;
    if (mTarget.Get()) Stop(false);
    ScopedWeakPtr<Unit> alive(target);
    mUnit->SetBuildTarget(target);
    if (!alive.Get()) return;
    mTarget.Set(target);
    mActive=true;
    float time=BuildTime(*mUnit,*target);
    float seconds=time/mUnit->GetAttributes().mValues[14];
    mIncrement=(1.f/seconds)*.1f;
    float delay=mUnit->GetUnitBlueprint()->mBuild.mFinishBuildAnimDelay;
    if (delay>0 && !target->HasCategory("UPGRADEMODULE"))
        mRelease=2.f*delay>seconds ? 0.f : (time-delay)/time;
    bool upgrade=target->HasCategory("UPGRADEMODULE");
    if (upgrade) mUnit->SetUpgrade(target->GetBlueprintId(),true);
    NotifyBuildUnit(*mUnit,"OnStartBuild",target,mMode.c_str());
    if (!alive.Get()) return;
    if (!mUnit->HasCategory("INSIGNIFICANTUNIT")) target->mUnitVariable.mUnknown20|=Engineer;
    if (upgrade) ChangeUnitLayer(*target,mUnit->mVariable.mLayer);
    if (alive.Get() && mBonus>0 && target->mRelatedUnit.Get()==mUnit) {
        target->Materialize(mBonus);
        auto* command=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front() : nullptr;
        if (!command) throw std::logic_error("build bonus requires an active command");
        float mass=command->mVariable.mUnknown68*mBonus;
        float energy=command->mVariable.mUnknown6C*mBonus;
        mUnit->mArmy->GetEconomy()->Refund({0,mass,0},false);
        mUnit->mArmy->GetEconomy()->Refund({energy,0,0},false);
        if (alive.Get()) CallEntityMethod(*target,"OnStartBuildWithBonus");
    }
}

bool CBuildTaskHelper::Step() {
    auto* target=mTarget.Get();
    if (!target) return false;
    if (mUnit->mUnitVariable.mFlags68[5])
        return !mUnit->HasState(UNITSTATE_Repairing) && target->mVariable.mUnknown64>=1;
    target->Materialize(mUnit->mEconomy.mConsumptionFraction*mIncrement);
    if (!mTarget.Get()) return false;
    float progress=target->mVariable.mUnknown64;
    Progress(*mUnit,*target,mPrevious,progress);
    if (mTarget.Get() && mPrevious<mRelease && progress>=mRelease && progress<1) {
        NotifyBuildUnit(*mUnit,"OnBuildPreRelease",target);
        if (mTarget.Get()) NotifyBuildUnit(*target,"OnBeingBuiltPreRelease",mUnit);
    }
    mPrevious=progress;
    mUnit->mUnitVariable.mUnknown2C[3]=progress;
    return progress==1;
}

CRepairTaskHelper::CRepairTaskHelper(Unit& unit):mUnit(&unit),mSim(unit.mSim) {}

CRepairTaskHelper::~CRepairTaskHelper() {
    if (!mUnit) return;
    Stop(false);
    mUnit->mUnitVariable.mUnknown2C[3]=0;
}

void CRepairTaskHelper::Stop(bool success) {
    if (mActive && !mUnit->IsDead()) {
        if (!success) Failed(*mUnit,mTarget,false);
        NotifyBuildUnit(*mUnit,"OnStopBuild",mTarget.Get(),"Repair");
    }
    if (mTarget.Get() && !mUnit->HasCategory("INSIGNIFICANTUNIT"))
        mTarget.Get()->mUnitVariable.mUnknown20&=~(Engineer|BeingRepaired);
    mUnit->SetBuildTarget(nullptr);
    mTarget.Set(nullptr);
    mActive=false;
}

void CRepairTaskHelper::Start(Unit* target,Unit* scriptTarget) {
    if (!target || mTarget.Get()==target) return;
    if (mTarget.Get()) Stop(false);
    ScopedWeakPtr<Unit> alive(target);
    mUnit->SetBuildTarget(target);
    if (!alive.Get()) return;
    mTarget.Set(target);
    mActive=true;
    float time=BuildTime(*mUnit,*target);
    auto& values=mUnit->GetAttributes().mValues;
    if (target->IsBeingBuilt()) {
        mIncrement=(1.f/(time/values[14]))*.1f;
        auto* owner=target->mRelatedUnit.Get();
        if (owner && owner->HasCategory("FACTORY")) {
            int count=1;
            auto members=owner->mGuards.mMembers;
            for (auto* entity:members) {
                auto* guard=entity->AsUnit();
                if (guard && guard!=mUnit && (guard->HasCategory("ENGINEER") ||
                    guard->HasCategory("FIELDENGINEER") || guard->HasCategory("REBUILDER")) &&
                    !guard->HasCategory("INSIGNIFICANTUNIT") && guard->HasState(UNITSTATE_Building))
                    ++count;
            }
            mIncrement=float(double(mIncrement)*BuildAssistPower(values[0],count));
            NotifyBuildUnit(*mUnit,"OnStartBuild",scriptTarget,"BuildAssist");
        } else NotifyBuildUnit(*mUnit,"OnStartBuild",scriptTarget,"MobileBuild");
        mUnit->mUnitVariable.mUnknown20|=Building;
        if (alive.Get() && !mUnit->HasCategory("INSIGNIFICANTUNIT")) target->mUnitVariable.mUnknown20|=Engineer;
    } else {
        float maximum=target->mVariable.mUnknown1C[1];
        if (!mUnit->HasCategory("INSIGNIFICANTUNIT")) target->mUnitVariable.mUnknown20|=BeingRepaired;
        mIncrement=(maximum/(time/(values[14]+(values[16]-1.f))))*.1f;
        NotifyBuildUnit(*mUnit,"OnStartBuild",scriptTarget,"Repair");
    }
}

bool CRepairTaskHelper::Step() {
    auto* target=mTarget.Get();
    if (!target) return false;
    auto& u=mUnit->mUnitVariable;
    if (!u.mFlags68[3] && !u.mFlags68[5]) {
        if (target->IsBeingBuilt()) {
            float before=target->mVariable.mUnknown64;
            target->Materialize(mIncrement);
            if (!mTarget.Get()) return false;
            float after=target->mVariable.mUnknown64;
            Progress(*mUnit,*target,before,after);
            u.mUnknown2C[3]=after;
            if (after!=1) return false;
            u.mUnknown20&=~Building;
            return true;
        }
        target->AdjustHealth(nullptr,mIncrement);
        if (!mTarget.Get()) return false;
    }
    auto& hp=target->mVariable.mUnknown1C;
    if (hp[0]/hp[1]!=1) return false;
    u.mUnknown20&=~Building;
    target->mUnitVariable.mUnknown20&=~BeingRepaired;
    return true;
}
} // namespace Moho
