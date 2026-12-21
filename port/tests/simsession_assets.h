#pragma once
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/BatchTexture.h"
#include "../src/moho/D3DTextureResource.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ScmResource.h"

namespace simsession {
struct SessionRules final : RRuleGameRules {
    Rules& inner;
    RUnitBlueprint unit{"sessionunit",this};
    RMeshBlueprint mesh{"model",this};
    RRawAnimBlueprint run{"run",this},turn{"turn",this};
    RAnimPackBlueprint combo{"combo",this};
    int NextBlueprintOrdinal() override { return 18; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    explicit SessionRules(Rules& value):inner(value) {
        unit.mDisplay.mMeshBlueprint=RResId("model");
        unit.mBlueprintOrdinal=18;
        mesh.mLODs.resize(3);
        auto& lod=mesh.mLODs[0];
        lod.mMeshName="unit-mesh-full";
        mesh.mLODs[1].mMeshName="cheap";
        lod.mMaterialSets.resize(1);
        auto& mat=lod.mMaterialSets[0].mMaterials.emplace_back();
        mat.mDiffuseName="a";mat.mNormalName="b";mat.mMaskName="c";
        mat.mTeamName="d";mat.mRampName="e";mat.mDamageName="f";
        mat.mDetailName="g";mat.mEffectName="h";
        run.mScaName="run.sca";turn.mScaName="turn.sca";
        combo.mRawAnimEntries={{"run",1,&run},{"missing",1,nullptr},{"turn",1,&turn}};
    }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Require(id.mName=="sessionunit");return &unit;
    }
    RMeshBlueprint* FindMesh(const RResId& id) override {
        Require(id.mName=="model");return &mesh;
    }
    RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
        return id.mName=="run"?&run:nullptr;
    }
    RAnimPackBlueprint* FindAnimPack(const RResId& id) override {
        return id.mName=="combo"?&combo:nullptr;
    }
    RAbilityBlueprint* FindAbility(const RResId& id) override { return inner.FindAbility(id); }
    const EntityCategory& LookupCategory(const char* text) const override { return inner.LookupCategory(text); }
    const BlueprintIndex<RUnitBlueprint>* Units() const override { return inner.Units(); }
};

inline unsigned liveAssets=0;
inline bool ready=true;
struct RequestRecord : DeferredResource {
    RequestRecord() { ++liveAssets; }
    ~RequestRecord() override { --liveAssets; }
    bool IsReady() const override { return ready; }
    const char* GetName() const override { std::abort(); }
};
inline void Wait(unsigned ms) { Require(!ready && ms==33);Show(ms);ready=true; }
struct Assets final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<DeferredResource> Request(const char* path,gpg::RType* type) override {
        U kind=type==gpg::RTYPE_Of<RScmResource>()?1:type==gpg::RTYPE_Of<RScaResource>()?2:
               type==gpg::RTYPE_Of<SBatchTextureData>()?3:type==gpg::RTYPE_Of<RD3DTextureResource>()?4:0;
        Require(kind);
        Show(kind);Name(path);ready=false;
        return std::make_shared<RequestRecord>();
    }
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Require(!watcher && type==gpg::RTYPE_Of<RScmResource>());
        Show(11);Name(path);
        if (!std::strcmp(path,"missing")) return {};
        return std::make_shared<int>();
    }
};
inline void RegisterAssets() {
    SCM_RegisterReflection();SCA_RegisterReflection();
    BATCHTEXTURE_RegisterReflection();RegisterD3DTextureTypes();
    gpg::SER_RunHelpers();
}
} // namespace simsession
