#include "../src/moho/WeaponBlueprint.h"
#include "anim_native.h"
#include "weaponbp_fixture.h"
#include "blueprint_catalog.h"

namespace weaponbp {
using namespace Moho;
struct Rules : animtest::Spec {
    EntityCategory ParseCategory(const char* name) override {
        EntityCategory category;
        category.mHelper.mRules=this;
        Category(name,[&](U value) { Check(category.mSet.Add(value).mInserted); });
        return category;
    }
};

struct Driver : animtest::Fixture {
    Rules rules;
    std::unique_ptr<RWeaponBlueprint> w;
    void Describe() {
        for (auto* e:{gpg::RTYPE_Of<ERuleBPWeaponBallisticArc>(),gpg::RTYPE_Of<ERuleBPWeaponTargetType>(),
                     gpg::RTYPE_Of<WeaponRangeCategory>()}) {
            auto* info=static_cast<gpg::REnumType*>(e);
            Check(!info->mPrefix);
            for (const auto& token:info->mEnums)
                std::printf("%s %d %s\n",e->GetName(),token.mValue,token.mName);
        }
        Metadata<RWeaponBlueprintFireCaps>();
        Metadata<RWeaponBlueprintDisallow>();
        Metadata<RWeaponBlueprintAmmo>();
        Metadata<RWeaponBlueprint>();
        RWeaponBlueprintAmmo ammo;
        Check(ammo.mBuildTime==10 && !ammo.mInitialStored && !ammo.mMaxStorage && !ammo.mEnergyCost && !ammo.mMassCost);
    }
    void Make(const std::string& name) {
        w=std::make_unique<RWeaponBlueprint>(name,&rules);
        Check(w->mSalvoSize==1 && w->mTargetRestrictByLayer.mSpec==&rules);
    }
    void LoadWeapon() { Load(*w); }
    void Trace() {
        auto& caps=w->mFireTargetLayerCaps;
        auto& disallow=w->mTargetRestrictByLayer;
        std::printf(" maps %u %u",unsigned(caps.mLayers.size()),unsigned(disallow.mLayers.size()));
        for (int l:{0,1,2,4,8,16,127,5}) {
            ELayer layer=ELayer(l);
            std::printf(" %u:",unsigned(caps.Get(layer)));
            auto c=disallow.Get(layer);
            Check(!c.mHelper.mRules || c.mHelper.mRules==&rules);
            std::printf("%d,%u",!!c.mHelper.mRules,c.mSet.mFirstWord);
            for (auto word:c.mSet.mWords) std::printf(",%08x",word);
        }
    }
    void Drop(bool) { w.reset(); }
};
} // namespace weaponbp

int main(int argc,char** argv) {
    Moho::WEAPON_RegisterReflection();
    gpg::SER_RunHelpers();
    {
        // Defined behavior for invalid initial tokens and absent game rules.
        Moho::RWeaponBlueprintFireCaps caps;
        caps.mAir="bad";
        caps.PostLoad();
        weaponbp::Check(caps.mLayers.at(Moho::LAYER_Air)==Moho::LAYER_None);
        Moho::RWeaponBlueprintDisallow reject(nullptr);
        reject.PostLoad();
        reject.mDefault="ALL";
        bool caught=false;
        try { reject.PostLoad(); }
        catch (const std::runtime_error&) { caught=true; }
        weaponbp::Check(caught && reject.mLayers.empty());
    }
    int result=weaponbp::Cases<weaponbp::Driver>(argc,argv);
    if (argc<=1 || std::string(argv[1])!="--input") {
        catalogtest::Driver<Moho::RWeaponBlueprint> catalog;
        catalogtest::Run(catalog,argc>1 ? std::atoi(argv[1]) : 128,false,"weaponbp64.tmp");
    }
    weaponbp::Check(!Moho::RBlueprint::InstanceCount());
    return result;
}
