#include "rulecatalog_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Hash.h"

namespace rulecatalog {
using namespace Moho;
struct Blueprint final : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Fixture {
    ScriptState vm,target;
    RRuleGameRulesImpl rules{vm.Get()};
    RRuleGameRules& api=rules;
    void Add(unsigned type,const std::string& name,void* token) {
        switch (type) {
        case 0: rules.mUnits.emplace(name,static_cast<RUnitBlueprint*>(token)); break;
        case 1: rules.mProjectiles.emplace(name,static_cast<RProjectileBlueprint*>(token)); break;
        case 2: rules.mProps.emplace(name,static_cast<RPropBlueprint*>(token)); break;
        case 3: rules.mMeshes.emplace(name,static_cast<RMeshBlueprint*>(token)); break;
        case 4: rules.mAbilities.emplace(name,static_cast<RAbilityBlueprint*>(token)); break;
        case 5: rules.mWeapons.emplace(name,static_cast<RWeaponBlueprint*>(token)); break;
        case 6: rules.mAnimTrees.emplace(name,static_cast<RAnimTreeBlueprint*>(token)); break;
        case 7: rules.mRawAnims.emplace(name,static_cast<RRawAnimBlueprint*>(token)); break;
        case 8: rules.mAnimPacks.emplace(name,static_cast<RAnimPackBlueprint*>(token)); break;
        case 9: rules.mCostumes.emplace(name,static_cast<REntityCostumeBlueprint*>(token)); break;
        case 10: rules.mCostumeSets.emplace(name,static_cast<REntityCostumeSetBlueprint*>(token)); break;
        case 11: rules.mVendors.emplace(name,static_cast<RVendorBlueprint*>(token)); break;
        case 12: rules.mVendorCostumeItems.emplace(name,static_cast<RVendorCostumeItemBlueprint*>(token)); break;
        case 13: rules.mVendorWeaponItems.emplace(name,static_cast<RVendorWeaponItemBlueprint*>(token)); break;
        case 14: rules.mSkirmishEngineers.emplace(name,static_cast<RAiSkirmishEngineerBlueprint*>(token)); break;
        case 15: rules.mSkirmishFactories.emplace(name,static_cast<RAiSkirmishFactoryBlueprint*>(token)); break;
        case 16: rules.mSkirmishForms.emplace(name,static_cast<RAiSkirmishFormBlueprint*>(token)); break;
        case 17: rules.mPlatoons.emplace(name,static_cast<RPlatoonBlueprint*>(token)); break;
        case 18: rules.mSkirmishResponses.emplace(name,static_cast<RAiSkirmishResponseBlueprint*>(token)); break;
        case 19: rules.mSkirmishBases.emplace(name,static_cast<RAiSkirmishBaseBlueprint*>(token)); break;
        case 20: rules.mSkirmishArchetypes.emplace(name,static_cast<RAiSkirmishArchetypeBlueprint*>(token)); break;
        case 21: rules.mEmitters.emplace(gpg::HashBytes(name.data(),unsigned(name.size())),static_cast<REmitterBlueprint*>(token)); break;
        case 22: rules.mBeams.emplace(gpg::HashBytes(name.data(),unsigned(name.size())),static_cast<RBeamBlueprint*>(token)); break;
        case 23: rules.mTrails.emplace(gpg::HashBytes(name.data(),unsigned(name.size())),static_cast<RTrailBlueprint*>(token)); break;
        default: std::abort();
        }
    }
    void Finish(int n) {
        Require(api.Units()==&rules.mUnits);
        Require(api.Projectiles()==&rules.mProjectiles);
        Require(api.Props()==&rules.mProps);
        Require(api.Meshes()==&rules.mMeshes);
        Require(api.SkirmishEngineers()==&rules.mSkirmishEngineers);
        Require(api.SkirmishFactories()==&rules.mSkirmishFactories);
        Require(api.SkirmishForms()==&rules.mSkirmishForms);
        Require(api.SkirmishResponses()==&rules.mSkirmishResponses);
        Require(api.SkirmishBases()==&rules.mSkirmishBases);
        Require(api.SkirmishArchetypes()==&rules.mSkirmishArchetypes);
        Require(api.Footprints()==&rules.mFootprints && &api.GetMutex()==&rules.GetMutex());
        rules.mFootprints.mFootprints.emplace_back();
        Require(api.ClosestFootprint(SFootprint{},nullptr)==&rules.mFootprints.mFootprints.front());
        for (int i=0;i<n;++i)
            rules.mBlueprints.push_back(std::make_unique<Blueprint>("entry",&rules));
        std::printf("%u %d ",api.UnitCount(),api.NextBlueprintOrdinal());
        for (int i=-1;i<=n;++i) {
            auto* record=api.AtOrdinal(i);
            std::printf("%d ",record ? record->mBlueprintOrdinal : -1);
        }
    }
    void Find(const std::string& name) {
        RResId id;
        id.mName=name;
        const void* values[]={
            api.FindUnit(id),
            api.FindProjectile(id),
            api.FindProp(id),
            api.FindMesh(id),
            api.FindAbility(id),
            api.FindWeapon(id),
            api.FindAnimTree(id),
            api.FindRawAnim(id),
            api.FindAnimPack(id),
            api.FindCostume(id),
            api.FindCostumeSet(id),
            api.FindVendor(id),
            api.FindVendorCostumeItem(id),
            api.FindVendorWeaponItem(id),
            api.FindSkirmishEngineer(id),
            api.FindSkirmishFactory(id),
            api.FindSkirmishForm(id),
            api.FindPlatoon(id),
            api.FindSkirmishResponse(id),
            api.FindSkirmishBase(id),
            api.FindSkirmishArchetype(id),
            api.FindEmitterId(id),api.FindEmitter(name),api.FindBeam(id),
            api.FindTrailId(id),api.FindTrail(name),api.FindEntity(id),
            api.FindSkirmishItem(id),api.FindEffect(id)
        };
        for (auto* token:values) std::printf("%u ",Index(token));
    }
    void Script(const std::string& code) { Require(!vm.Run(code,"@fixture")); }
    bool Resolve(std::string& s) { return api.ResolveName(s); }
    void Copy(int n,bool same) {
        auto* dest=same ? vm.Get() : target.Get();
        auto object=api.GetBlueprint(dest,n);
        Require(object.Push());
        int kind=lua_type(dest,-1);
        std::printf("%d ",kind);
        if (kind) Print(bpdata::Export(dest,-1));
        lua_pop(dest,1);
        Require(!lua_gettop(vm.Get()) && !lua_gettop(target.Get()));
    }
};
}
int main(int argc,char** argv) {
    return rulecatalog::Run<rulecatalog::Fixture>(argc>1 ? std::atoi(argv[1]) : 128);
}
