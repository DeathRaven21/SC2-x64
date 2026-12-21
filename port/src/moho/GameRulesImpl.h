#pragma once
#include "GameRules.h"
#include "FootprintBlueprint.h"
#include "CategoryMap.h"
#include "DiskWatchListener.h"
#include "ScriptState.h"
#include <memory>
#include <set>
#include <list>
#include "RuleEffectIndex.h"

namespace gpg { struct MD5Context; }
namespace Moho {
void RULES_RegisterReflection();
class CBackgroundTaskControl;
class LuaInitGroup;

struct RuleWatch {
    double (*seconds)()=nullptr;
    std::string (*toVirtual)(const char*)=nullptr;
};

struct PendingRuleReload {                                                      // 0x5acbd0
    float deadline;
    std::string path;
    unsigned count;
};

struct RuleStartup {
    CDiskWatchHost* watch=nullptr;
    LuaInitGroup* core=nullptr;
    bool (*load)(lua_State*,const char*)=nullptr;
    void (*evict)(const char*)=nullptr;
    bool spewBlueprints=false; // Set from CommandLine::Find("/spewbp") at startup.
};

// The named maps are non-owning indices. Ordinary blueprint objects live in
// ordinal order, independent of the iteration order of the named maps.
class RRuleGameRulesImpl final : public RRuleGameRules, public CDiskWatchListener {
public:
    static std::unique_ptr<RRuleGameRulesImpl> Create(const std::string& encodedMods,
        CBackgroundTaskControl* task=nullptr,const RuleStartup& startup={});     // 0x5ace90
    RRuleGameRulesImpl();
    ~RRuleGameRulesImpl() override;                                             // 0x5b3e00
    void PublishCategories(lua_State*) const;
    void FinishCategories();                                                   // 0x5b47a0
    lua_State* State() const { return mState; }
    bool SpewBlueprints() const { return mSpewBlueprints; }
    struct AttachedState {
        lua_State* state;
        std::set<unsigned> dirty;
    };
    void AttachState(lua_State*) override;                                     // 0x5b4d60
    void DetachState(lua_State*) override;                                     // 0x5b5a00
    void UpdateState(lua_State*) override;                                     // 0x5b5390
    void UpdateState(lua_State*,const RuleWatch&);
    const std::list<PendingRuleReload>& PendingReloads() const { return mPendingReloads; }
    void ApplyBlueprint(RBlueprint&,LuaObject&);                               // 0x5b46b0
    const std::vector<AttachedState>& AttachedStates() const { return mAttached; }
    void ResetScriptState() override;                                                   // 0x5b4570
    void Collect() override;                                                            // 0x5b4600
    // Supply a script state that outlives this catalog.
    explicit RRuleGameRulesImpl(lua_State* state);
    RRuleGameRulesImpl(const RRuleGameRulesImpl&)=delete;
    RRuleGameRulesImpl& operator=(const RRuleGameRulesImpl&)=delete;
    void UpdateDigest(gpg::MD5Context&,std::ostream* trace=nullptr);             // 0x5b7070
    int NextBlueprintOrdinal() override { return int(mBlueprints.size()); }     // 0x5acc30
    RBlueprint* AtOrdinal(int) const override;                                 // 0x5b6f60
    const SRuleFootprintsBlueprint* Footprints() const override { return &mFootprints; } // 0x5acc40
    const SFootprint* ClosestFootprint(const SFootprint& query,const char*) override {
        return mFootprints.Closest(query);
    }
    LuaObject GetBlueprint(lua_State*,int ordinal) override;                   // 0x5b4bf0
    bool ResolveName(std::string&) override;                                  // 0x5b7230
    gpg::TimedMutex& GetMutex() override { return mMutex; }                     // 0x5b4be0
    void IndexEntity(const REntityBlueprint&,const char* group);                // 0x5ad700
    void ApplyUnitCategories(RUnitBlueprint&);                                 // 0x5b4a80
    const EntityCategory& LookupCategory(const char*) const override;           // 0x5b6f90
    EntityCategory ParseCategory(const char*) override;                         // 0x5b7040
    unsigned UnitCount() const override { return unsigned(mUnits.size()); }     // 0x5accf0

    const BlueprintIndex<RUnitBlueprint>* Units() const override { return &mUnits; } // 0x5acc50
    const BlueprintIndex<RProjectileBlueprint>* Projectiles() const override { return &mProjectiles; } // 0x5acc80
    const BlueprintIndex<RPropBlueprint>* Props() const override { return &mProps; } // 0x5acc60
    const BlueprintIndex<RMeshBlueprint>* Meshes() const override { return &mMeshes; } // 0x5acc70
    const BlueprintIndex<RAiSkirmishEngineerBlueprint>* SkirmishEngineers() const override { return &mSkirmishEngineers; } // 0x5acc90
    const BlueprintIndex<RAiSkirmishFactoryBlueprint>* SkirmishFactories() const override { return &mSkirmishFactories; } // 0x5acca0
    const BlueprintIndex<RAiSkirmishFormBlueprint>* SkirmishForms() const override { return &mSkirmishForms; } // 0x5accb0
    const BlueprintIndex<RAiSkirmishResponseBlueprint>* SkirmishResponses() const override { return &mSkirmishResponses; } // 0x5accc0
    const BlueprintIndex<RAiSkirmishBaseBlueprint>* SkirmishBases() const override { return &mSkirmishBases; } // 0x5accd0
    const BlueprintIndex<RAiSkirmishArchetypeBlueprint>* SkirmishArchetypes() const override { return &mSkirmishArchetypes; } // 0x5acce0

    RUnitBlueprint* FindUnit(const RResId&) override;                          // 0x5b5bb0
    RProjectileBlueprint* FindProjectile(const RResId&) override;              // 0x5b5c80
    RPropBlueprint* FindProp(const RResId&) override;                          // 0x5b5d50
    RMeshBlueprint* FindMesh(const RResId&) override;                          // 0x5b5e20
    RAbilityBlueprint* FindAbility(const RResId&) override;                    // 0x5b5f30
    RWeaponBlueprint* FindWeapon(const RResId&) override;                      // 0x5b6450
    RAnimTreeBlueprint* FindAnimTree(const RResId&) override;                  // 0x5b6b10
    RRawAnimBlueprint* FindRawAnim(const RResId&) override;                    // 0x5b6be0
    RAnimPackBlueprint* FindAnimPack(const RResId&) override;                  // 0x5b6cb0
    REntityCostumeBlueprint* FindCostume(const RResId&) override;              // 0x5b6d80
    REntityCostumeSetBlueprint* FindCostumeSet(const RResId&) override;        // 0x5b6e50
    RVendorBlueprint* FindVendor(const RResId&) override;                      // 0x5b61e0
    RVendorCostumeItemBlueprint* FindVendorCostumeItem(const RResId&) override;// 0x5b62b0
    RVendorWeaponItemBlueprint* FindVendorWeaponItem(const RResId&) override;  // 0x5b6380
    RAiSkirmishEngineerBlueprint* FindSkirmishEngineer(const RResId&) override;// 0x5b6560
    RAiSkirmishFactoryBlueprint* FindSkirmishFactory(const RResId&) override;  // 0x5b6630
    RAiSkirmishFormBlueprint* FindSkirmishForm(const RResId&) override;        // 0x5b6700
    RPlatoonBlueprint* FindPlatoon(const RResId&) override;                    // 0x5b67d0
    RAiSkirmishResponseBlueprint* FindSkirmishResponse(const RResId&) override;// 0x5b68a0
    RAiSkirmishBaseBlueprint* FindSkirmishBase(const RResId&) override;        // 0x5b6970
    RAiSkirmishArchetypeBlueprint* FindSkirmishArchetype(const RResId&) override;// 0x5b6a40
    REntityBlueprint* FindEntity(const RResId&) override;                       // 0x5b5ef0
    RAiSkirmishItemBlueprint* FindSkirmishItem(const RResId&) override;          // 0x5b6520
    REmitterBlueprint* FindEmitterId(const RResId&) override;                   // 0x5b6000
    REmitterBlueprint* FindEmitter(const std::string&) override;               // 0x5b6060
    RBeamBlueprint* FindBeam(const RResId&) override;                           // 0x5b60c0
    RTrailBlueprint* FindTrailId(const RResId&) override;                       // 0x5b6120
    RTrailBlueprint* FindTrail(const std::string&) override;                   // 0x5b6180
    REffectBlueprint* FindEffect(const RResId&) override;                       // 0x5b6f20

private:
    void CollectUnlocked();
    std::unique_ptr<ScriptState> mOwnedState;
    gpg::TimedMutex mMutex;                                                    // +0x34
    lua_State* mState;                                                        // +0x3c
    std::vector<AttachedState> mAttached;                                     // +0x40
public:
    SRuleFootprintsBlueprint mFootprints;                                      // +0x50
    BlueprintIndex<RUnitBlueprint> mUnits;                                     // +0x5c
    BlueprintIndex<RProjectileBlueprint> mProjectiles;                         // +0x68
    BlueprintIndex<RPropBlueprint> mProps;                                     // +0x74
    BlueprintIndex<RMeshBlueprint> mMeshes;                                    // +0x80
    RuleEffectIndex<REmitterBlueprint> mEmitters;             // +0x8c
    RuleEffectIndex<RBeamBlueprint> mBeams;                  // +0xb8
    RuleEffectIndex<RTrailBlueprint> mTrails;                // +0xe4
    BlueprintIndex<RAbilityBlueprint> mAbilities;                              // +0x110
    BlueprintIndex<RWeaponBlueprint> mWeapons;                                 // +0x11c
    BlueprintIndex<RAnimTreeBlueprint> mAnimTrees;                             // +0x128
    BlueprintIndex<RRawAnimBlueprint> mRawAnims;                               // +0x134
    BlueprintIndex<RAnimPackBlueprint> mAnimPacks;                             // +0x140
    BlueprintIndex<REntityCostumeBlueprint> mCostumes;                         // +0x14c
    BlueprintIndex<REntityCostumeSetBlueprint> mCostumeSets;                   // +0x158
    BlueprintIndex<RVendorBlueprint> mVendors;                                 // +0x164
    BlueprintIndex<RVendorCostumeItemBlueprint> mVendorCostumeItems;           // +0x170
    BlueprintIndex<RVendorWeaponItemBlueprint> mVendorWeaponItems;             // +0x17c
    BlueprintIndex<RAiSkirmishEngineerBlueprint> mSkirmishEngineers;           // +0x188
    BlueprintIndex<RAiSkirmishFactoryBlueprint> mSkirmishFactories;            // +0x194
    BlueprintIndex<RAiSkirmishFormBlueprint> mSkirmishForms;                   // +0x1a0
    BlueprintIndex<RPlatoonBlueprint> mPlatoons;                               // +0x1ac
    BlueprintIndex<RAiSkirmishResponseBlueprint> mSkirmishResponses;           // +0x1b8
    BlueprintIndex<RAiSkirmishBaseBlueprint> mSkirmishBases;                   // +0x1c4
    BlueprintIndex<RAiSkirmishArchetypeBlueprint> mSkirmishArchetypes;         // +0x1d0
    std::vector<std::unique_ptr<RBlueprint>> mBlueprints;                       // +0x1dc
    CategoryMap mCategories{this};                                             // +0x1ec
private:
    std::list<PendingRuleReload> mPendingReloads;                               // +0x1f0
    bool mSpewBlueprints=false;
};

} // namespace Moho
