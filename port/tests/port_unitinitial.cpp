#include "unitinitial_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/EngineStats.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitInitialization.h"

namespace unitinitial {
using namespace Moho;
struct Rules : RRuleGameRules {
    const Sample& q;
    EntityCategory category;
    std::unique_ptr<RAbilityBlueprint> abilities[6];
    explicit Rules(const Sample& q) : q(q) {
        category.mHelper.mRules=this;
        category.mSet.Add(3);category.mSet.Add(390);
        for (U i=0;i<6;++i) {
            abilities[i]=std::make_unique<RAbilityBlueprint>(q.Id(i),this);
            abilities[i]->mResourceId.Assign(q.Id(i).c_str());
            abilities[i]->mInitiallyEnabled=q.Enabled(i);
        }
    }
    int NextBlueprintOrdinal() override { return int(q.Ordinal()); }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!*name);return category;
    }
    RAbilityBlueprint* FindAbility(const RResId& id) override {
        U i=q.Lookup(id.mName);
        return i==6?nullptr:abilities[i].get();
    }
};
struct Army : SimArmy {
    Sim* sim;
    explicit Army(Sim* s):sim(s) {}
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
static void Run(const Sample& q) {
    Sim sim;
    Rules rules(q);
    Army army(&sim);
    RUnitBlueprint bp("unit",&rules),other("builder",&rules);
    Unit unit{&sim},builder{&sim};
    sim.mTick=int(800+q.n);sim.mRules=&rules;
    unit.mConstant.mBlueprint=&bp;builder.mConstant.mBlueprint=&other;
    auto& attrs=unit.GetAttributes();
    auto& c=unit.mUnitConstant;
    InitializeUnitConstants(c);
    Check(c.mStats && c.mStats.use_count()==1 && !c.mUnknown00 && !c.mUnknown0C && !c.mUnknown1C);
    Check(c.mStats->Root()->mName=="Root" && c.mStats->GetItem("unit_condition")!=nullptr);
    { auto owner=c.mStats;Check(c.mStats.use_count()==2); }
    for (float v:c.mValues) Check(v==1);
    auto& i=bp.mIntel;
    i.mVisionRadius=q.Intel(0);i.mWaterVisionRadius=q.Intel(1);
    i.mRadarRadius=q.Intel(2);i.mSonarRadius=q.Intel(3);i.mOmniRadius=q.Intel(4);
    i.mRadarStealthFieldRadius=q.Intel(5);i.mSonarStealthFieldRadius=q.Intel(6);i.mCloakFieldRadius=q.Intel(7);
    auto& g=bp.mGeneral;
    g.mExperienceGainMultiplier=q.Gain();
    g.mCommandCaps=ERuleBPUnitCommandCaps(q.Command());g.mToggleCaps=ERuleBPUnitToggleCaps(q.Toggle());
    bp.mAI.mAttacker.mInitialFireState=EFireState(q.Fire());
    auto& e=bp.mEconomy;
    auto& d=bp.mDefense;
    bp.mBuild.mAssistMultiplier=q.F(0);bp.mPhysics.mElevation=q.F(1);
    e.mProductionPerSecondEnergy=q.F(11);e.mProductionPerSecondMass=q.F(12);e.mProductionPerSecondResearch=q.F(13);
    e.mBuildRate=q.F(14);e.mCaptureRate=q.F(15);e.mRepairRate=q.F(16);
    bp.mBuild.mRepairScanRadius=q.F(17);bp.mBuild.mMaxRepairDistance=q.F(18);
    e.mMaxCaptureDistance=q.F(19);d.mRepairRegenRate=q.F(20);
    e.mBuildEnergyCostMultiplier=q.F(21);e.mBuildMassCostMultiplier=q.F(22);e.mBuildTimeMultiplier=q.F(23);
    d.mRegenRate=q.F(24);d.mDamageReductionMultiplier=q.F(25);
    g.mJumpRange=q.F(27);g.mTeleportRange=q.F(28);
    d.mHealth=q.F(29);d.mMaxHealth=q.F(30);
    e.mBuildTime=q.F(31);e.mMassValue=q.F(32);e.mEnergyValue=q.F(33);
    builder.mConstant.mEntity={q.BuilderId()};
    if (q.Excluded()) other.mBuild.mExcludedBuildModifiers.mSet.Add(q.Ordinal());
    for (U j=0;j<3;++j) builder.GetAttributes().mValues[21+j]=q.F(34+j);
    for (U j=0;j<q.Count();++j) bp.mAbilities.push_back({q.Requested(j),q.Slot(j)});
    for (U j=0;j<q.Groups();++j) {
        RUnitBlueprintUpgradeInfo group;
        group.mEnabled=bool(j&1);
        for (U k=0;k<q.Members(j);++k) group.mUpgradeUnits.push_back(q.Name(j,k));
        bp.mUpgrades.push_back(group);
    }
    SUnitCreationData data(army,bp,gpg::Vector3{},0,q.HasBuilder()?&builder:nullptr,q.Complete());
    unit.mRelatedUnit.Set(data.mBuilder);
    InitializeUnitAttributes(unit,data);
    SetUnitConstructionCosts(unit);
    InstallUnitAbilities(unit);
    Check(attrs.mBlueprint==&bp && attrs.mCategory.mHelper.mRules==&rules);
    Check(attrs.mCategory.mSet.mFirstWord==0 && attrs.mCategory.empty() && rules.category.mSet.Count()==2);
    Check(unit.mUnknown1A0 && !unit.IsBeingBuilt());
    auto& v=unit.mUnitVariable;
    Out(v.mUnknown00.value);Out(v.mUnknown04[0]);
    for (U j=0;j<2;++j) Out(Bits(unit.mVariable.mUnknown1C[j]));
    Out(Bits(unit.mVariable.mUnknown64));
    for (U w:unit.mVariable.mAttributes.mWords) Out(w);
    for (float value:attrs.mValues) Out(Bits(value));
    Out(attrs.mCommandCaps);Out(attrs.mToggleCaps);Out(attrs.mFireState);
    for (float value:c.mValues) Out(Bits(value));
    Out(U(v.mAbilities.size()));
    for (auto& a:v.mAbilities) {
        Emit(a.mBlueprint->mResourceId.mName);Emit(a.mName);Out(a.mEnabled);
        Check(a.mActivationTick==-1 && a.mCooldownTick==-1 && !a.mCommandTask && !a.mActivated);
    }
    Out(U(v.mUpgrades.size()));
    for (auto& u:v.mUpgrades) { Out(u.mUnknown00);Emit(u.mName); }
}
} // namespace unitinitial
int main(int argc,char** argv) { return unitinitial::Cases(argc,argv,unitinitial::Run); }
