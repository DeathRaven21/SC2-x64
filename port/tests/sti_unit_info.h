#pragma once
#include "commandtask_native.h"
#include "stiunitinfo_fixture.h"
#include "../src/moho/STIUnitInfo.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/AbilityBlueprint.h"

namespace unit64 {
using namespace Moho;
using namespace unitinfo;
using Weapon=UnitWeaponInfo;
using Ability=UnitAbilityInfo;
using Upgrade=UnitUpgrade;

struct Setup {
    struct RuleSet : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    RAbilityBlueprint bp{"test",&rules};
    command64::Probe task;
    gpg::RType* types[3]{};

    Setup() {
        command64::Register();
        STI_RegisterUnitInfo();
        STI_RegisterUnitInfo();
        gpg::SER_RunHelpers();
        gpg::RTYPE_Register(&typeid(RuleSet),gpg::RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        Type<Weapon>(0);
        Type<Ability>(1);
        Type<Upgrade>(2);
        auto t=types[1];
        Check(t->mBases.size()==1 && !t->mBases[0].mOffset && t->mBases[0].mType==gpg::RTYPE_Of<STIAbilityInfo>());
    }
    template<class T> void Type(U j) {
        auto* t=types[j]=gpg::RTYPE_Of<T>();
        Check(t && t->mSize==sizeof(T) && t->mSerSave && t->mSerLoad);
        for (auto* op:t->mFuncs) Check(bool(op)==(j==1));
        std::printf("%s %d\n",t->GetName(),t->mVersion);
    }
    std::array<gpg::RRef,3> References() {
        return {gpg::REF_MakeDynamic(static_cast<RRuleGameRules*>(&rules)),gpg::REF_MakeDynamic(&bp),
                gpg::REF_MakeDynamic(static_cast<CCommandTask*>(&task))};
    }
    void Bind(gpg::WriteArchive& a) { for (auto r:References()) a.PreRegisterOwned(r); }
    void Bind(gpg::ReadArchive& a) { for (auto r:References()) a.PreRegister(r); }

    static EntityCategory& Category(Weapon& v,U j) {
        return !j ? v.mUnknown00:j==1 ? v.mUnknown28:v.mTargetRestrictByLayer[j-2];
    }
    void FillCategory(EntityCategory& c,U i,U j) {
        c=EntityCategory{};
        c.mHelper.mRules=Rules(i,j) ? &rules:nullptr;
        for (U k:Ordinals(i,j)) c.mSet.Add(k);
    }
    void VerifyCategory(EntityCategory& c,U i,U j) {
        Check(!c.mHelper.mRules || c.mHelper.mRules==&rules);
        CheckCategory(i,j,c.mHelper.mRules!=nullptr,c.mSet.mFirstWord,c.mSet.mWords.begin(),c.mSet.mWords.end());
    }
    void Fill(Weapon& v,U i) {
        Sample s(i);
        for (U j=0;j<7;++j) FillCategory(Category(v,j),i,j);
        v.mLayer=ELayer(s.layer);
        v.mUnknown120=s.f0;
        v.mUnknown124=s.f1;
        v.mUnknown128=s.f2;
        v.mUnknown12C=s.flag;
    }
    void Fill(Ability& v,U i) {
        Sample s(i);
        v.mBlueprint=s.bp? &bp:nullptr;
        v.mActivationTick=s.activation;
        v.mCooldownTick=s.cooldown;
        v.mState=EAbilityStateType(s.state);
        v.mEnabled=s.enabled;
        v.mActivated=s.activated;
        v.mName=s.name;
        v.mCommandTask=s.task? &task:nullptr;
    }
    void Fill(Upgrade& v,U i) {
        Sample s(i);
        v.mUnknown00=s.upgrade;
        v.mName=s.label;
    }
    void Verify(Weapon& v,U i) {
        for (U j=0;j<7;++j) VerifyCategory(Category(v,j),i,j);
        CheckWeapon(i,v.mLayer,v.mUnknown120,v.mUnknown124,v.mUnknown128,v.mUnknown12C);
    }
    void Verify(Ability& v,U i) {
        Check(!v.mBlueprint || v.mBlueprint==&bp);
        Check(!v.mCommandTask || v.mCommandTask==&task);
        CheckAbility(i,v.mBlueprint!=nullptr,v.mActivationTick,v.mCooldownTick,v.mState,
                     v.mEnabled,v.mActivated,v.mName,v.mCommandTask!=nullptr);
    }
    void Verify(Upgrade& v,U i) { CheckUpgrade(i,v.mUnknown00,v.mName); }
};
} // namespace unit64
