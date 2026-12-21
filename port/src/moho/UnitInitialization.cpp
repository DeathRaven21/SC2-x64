#include "UnitInitialization.h"
#include "AbilityBlueprint.h"
#include "CommandControl.h"
#include "EngineStats.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
void InitializeUnitConstants(SSTIUnitConstantData& data) {
    data.mUnknown00=false;
    // Keep the exact Stats dynamic type. Its destructor is nonvirtual.
    struct Storage { Stats<StatItem> tree; };
    auto storage=std::make_shared<Storage>();
    data.mStats=std::shared_ptr<Stats<StatItem>>(storage,&storage->tree);
    data.mUnknown0C=false;
    data.mValues.fill(1);
    data.mUnknown1C=false;
}

void SetIntelRadii(EntityAttributes& attrs,const RUnitBlueprint& bp) {
    const auto& i=bp.mIntel;
    const unsigned radii[]{i.mVisionRadius,i.mWaterVisionRadius,i.mRadarRadius,
                           i.mSonarRadius,i.mOmniRadius,i.mRadarStealthFieldRadius,
                           i.mSonarStealthFieldRadius,i.mCloakFieldRadius};
    for (unsigned j=0;j<8;++j)
        attrs.mWords[j]=radii[j]?radii[j]|0x80000000u:0;
}

void ApplyUnitAttributes(UnitAttributes& a,RUnitBlueprint& bp,RRuleGameRules& rules) {
    a.mBlueprint=&bp;
    a.mCategory=rules.LookupCategory("");
    const auto& econ=bp.mEconomy;
    const auto& def=bp.mDefense;
    const auto& general=bp.mGeneral;
    auto& v=a.mValues;
    v[1]=gpg::LoadX87(bp.mPhysics.mElevation);
    // The category's rules pointer survives clearing the copied set.
    a.mCategory.mSet.mFirstWord=0;
    a.mCategory.mSet.ResetStorage();
    v[0]=gpg::LoadX87(bp.mBuild.mAssistMultiplier);
    v[24]=gpg::LoadX87(def.mRegenRate);
    v[14]=gpg::LoadX87(econ.mBuildRate);
    v[15]=gpg::LoadX87(econ.mCaptureRate);
    v[16]=gpg::LoadX87(econ.mRepairRate);
    v[17]=gpg::LoadX87(bp.mBuild.mRepairScanRadius);
    v[18]=gpg::LoadX87(bp.mBuild.mMaxRepairDistance);
    v[19]=gpg::LoadX87(econ.mMaxCaptureDistance);
    v[20]=gpg::LoadX87(def.mRepairRegenRate);
    v[27]=gpg::LoadX87(general.mJumpRange);
    v[28]=gpg::LoadX87(general.mTeleportRange);
    v[25]=gpg::LoadX87(def.mDamageReductionMultiplier);
    v[26]=float(general.mExperienceGainMultiplier);
    v[11]=gpg::LoadX87(econ.mProductionPerSecondEnergy);                        // 0x7af190
    v[12]=gpg::LoadX87(econ.mProductionPerSecondMass);
    v[13]=gpg::LoadX87(econ.mProductionPerSecondResearch);
    v[21]=gpg::LoadX87(econ.mBuildEnergyCostMultiplier);
    v[22]=gpg::LoadX87(econ.mBuildMassCostMultiplier);
    v[23]=gpg::LoadX87(econ.mBuildTimeMultiplier);
    a.mCommandCaps=general.mCommandCaps;
    a.mToggleCaps=general.mToggleCaps;
    a.mFireState=bp.mAI.mAttacker.mInitialFireState;
}

void InitializeUnitAttributes(Unit& u,const SUnitCreationData& data) {          // 0x795cbc
    auto& bp=*data.mBlueprint;
    u.mUnknown1A0=true;
    auto& v=u.mVariable;
    v.mUnknown1C[1]=gpg::LoadX87(bp.mDefense.mMaxHealth);
    v.mUnknown1C[0]=data.mFlag30?bp.mDefense.mHealth:1.f;
    v.mUnknown64=data.mFlag30?1.f:0.f;
    v.mUnknown114=false;
    SetIntelRadii(v.mAttributes,bp);
    auto* builder=u.mRelatedUnit.Get();
    u.mUnitVariable.mUnknown00=builder?builder->GetId():EntId{0xf0000000u};
    ApplyUnitAttributes(u.GetAttributes(),bp,*u.mSim->mRules);
    u.mUnitVariable.mUnknown04[0]=u.mSim->mTick;
}

void SetUnitConstructionCosts(Unit& u) {                                      // 0x7966f2
    auto& bp=*u.GetUnitBlueprint();
    auto& econ=bp.mEconomy;
    float time=econ.mBuildTime,energy=econ.mEnergyValue,mass=econ.mMassValue;
    auto* builder=u.mRelatedUnit.Get();
    if (builder && !builder->GetUnitBlueprint()->mBuild.mExcludedBuildModifiers.mSet.Contains(
                              unsigned(bp.mBlueprintOrdinal))) {
        auto& costs=builder->GetAttributes().mValues;
        if (costs[23]>0) time=costs[23]*time;
        // MULSS loads the builder multiplier into the destination register.
        // Preserve that payload even if the source value is also a NaN.
        auto scale=[](float factor,float value) {
            return std::isnan(factor)?gpg::LoadX87(factor):factor*value;
        };
        energy=scale(costs[21],energy);
        mass=scale(costs[22],mass);
    }
    u.mUnitConstant.mValues={time,mass,energy};
}

void AddUnitAbility(Unit& unit,RAbilityBlueprint& bp,const std::string& slot) {
    if (FindUnitAbility(unit,bp.mResourceId.mName) || (!slot.empty() && FindUnitAbilitySlot(unit,slot))) return;
    UnitAbilityInfo info;
    static_cast<STIAbilityInfo&>(info)=STIAbilityInfo(bp,slot);
    auto& items=unit.mUnitVariable.mAbilities;
    items.InsertRange(items.end(),&info,&info+1);                              // 0x7a1f70
}

void InstallUnitAbilities(Unit& unit) {                                       // 0x796931
    auto& bp=*unit.GetUnitBlueprint();
    auto& state=unit.mUnitVariable;
    state.mAbilities.reserve(bp.mAbilities.size());
    for (const auto& info:bp.mAbilities) {
        RResId id(info.mBlueprint.c_str());
        if (auto* ability=unit.mSim->mRules->FindAbility(id)) AddUnitAbility(unit,*ability,info.mSlot);
    }
    state.mUpgrades.reserve(bp.mUpgrades.size());
    for (const auto& group:bp.mUpgrades) {
        for (const auto& name:group.mUpgradeUnits) {
            UnitUpgrade upgrade{false,name};
            state.mUpgrades.InsertRange(state.mUpgrades.end(),&upgrade,&upgrade+1); // 0x7a1ff0
        }
    }
}
} // namespace Moho
