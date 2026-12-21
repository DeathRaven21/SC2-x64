#include "../src/moho/UnitBlueprint.h"
#include "unitbp_fixture.h"

namespace unitbp {
using namespace Moho;
using namespace bptest;
void Setup(bool binary) {
    entitytest::Register();
    UNIT_RegisterBlueprintReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    if (binary) return;
    Describe<RUnitBlueprintGeneral>();
    Describe<RUnitBlueprintDisplay>();
    Describe<RUnitBlueprintPhysics>();
    Describe<RUnitBlueprintAir>();
    Describe<RUnitBlueprintTransportBones>();
    Describe<RUnitBlueprintTransport>();
    Describe<RUnitBlueprintNavigation>();
    Describe<RUnitBlueprintAIAttacker>();
    Describe<RUnitBlueprintAI>();
    Describe<RUnitBlueprintBuildArmManipulator>();
    Describe<RUnitBlueprintBuild>();
    Describe<RUnitBlueprintDefenseShield>();
    Describe<RUnitBlueprintDefense>();
    Describe<RUnitBlueprintIntel>();
    Describe<RUnitBlueprintEconomy>();
    Describe<RUnitBlueprintCostume>();
    Describe<RUnitBlueprintUpgradeInfo>();
    Describe<RUnitBlueprintVendor>();
    Describe<RUnitBlueprintAbilityInfo>();
    Describe<RUnitBlueprint>();
}

struct Rules final : RRuleGameRules {
    Trace trace;
    int ordinal=0;
    SFootprint areas[2]{};
    // Identity tokens are never dereferenced by this catalog.
    alignas(std::max_align_t) std::max_align_t weapons[4]{};
    explicit Rules(int i) : trace(i) {}
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const SFootprint* ClosestFootprint(const SFootprint& area,const char* name) override {
        Footprint input;
        std::memcpy(&input,&area,sizeof input);
        int index=trace.Match(input,name);
        if (index<0) return nullptr;
        std::memcpy(&areas[index],&trace.selected[index],sizeof input);
        return &areas[index];
    }
    RWeaponBlueprint* FindWeapon(const RResId& id) override {
        int index=trace.Lookup(id.mName);
        return index<0 ? nullptr : reinterpret_cast<RWeaponBlueprint*>(weapons+index);
    }
    bool ResolveName(std::string& name) override { return trace.Resolve(name); }
};

std::string Apply(Environment& env,int pass) {
    Rules rules(pass);
    RUnitBlueprint data("initial",&rules);
    Check(data.mSpec==&rules && data.mBlueprintOrdinal==1 && data.mAnimTree.mBlueprintOrdinal==2);
    Check(data.mBuild.mExcludedBuildModifiers.mHelper.mRules==&rules && data.mEconomy.mBuildable.mHelper.mRules==&rules);
    CheckObject(&data,gpg::RTYPE_Of<RUnitBlueprint>());
    Check(data.AsUnit()==&data && !data.Query10());
    auto build=data.mBuild.GetDerivedObjectRef(),transport=data.mTransport.GetDerivedObjectRef();
    Check(build.mObj==&data.mBuild && build.mType==gpg::RTYPE_Of<RUnitBlueprintBuild>());
    Check(transport.mObj==&data.mTransport && transport.mType==gpg::RTYPE_Of<RUnitBlueprintTransport>());
    auto ref=gpg::REF_MakeDynamic(&data);
    auto result=U32(env.Apply(ref));
    entitytest::trace.clear();
    result+=env.Snapshot(ref);
    for (int repeat=0;repeat<(pass<0 ? 1 : 2);++repeat) {
        if (repeat) {
            data.mStrategicIconName.Assign("/skip");
            data.PostLoad();
        } else data.PostLoad(entitytest::host,entitytest::cache);
        result+=env.Snapshot(ref);
        result+=U32(data.Query10());
        result+=Bytes(data.mFootprint)+Bytes(data.mAltFootprint);
        for (const auto* ptr:{data.mPhysics.mFootprint,data.mPhysics.mAltFootprint})
            result+=U32(ptr ? 1+unsigned(ptr-rules.areas) : 0);
        result+=U32(unsigned(data.mResolvedWeapons.size()));
        for (auto* w:data.mResolvedWeapons)
            result+=U32(unsigned(reinterpret_cast<std::max_align_t*>(w)-rules.weapons));
    }
    return result+rules.trace.log+entitytest::trace;
}
void Archive(int n) {
    catalogtest::Driver<RUnitBlueprint> driver;
    catalogtest::Run(driver,n,false,"unit64.tmp");
}
void Finish() { entitytest::Shutdown(); }
} // namespace unitbp

int main(int argc,char** argv) { return unitbp::Run(argc,argv); }
