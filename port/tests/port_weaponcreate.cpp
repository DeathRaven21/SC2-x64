#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weaponcreate_fixture.h"
extern "C" {
#include <lua.h>
}

namespace weaponcreate {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    RProjectileBlueprint* reply=nullptr;
    Rules() {
        category.mHelper.mRules=this;category.mSet.Add(63);category.mSet.Add(251);
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RProjectileBlueprint* FindProjectile(const RResId& name) override {
        std::printf("(%s)",name.mName.c_str());return reply;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        std::printf("{%s}",name);return category;
    }
    EntityCategory ParseCategory(const char* name) override {
        std::printf("<%s>",name);
        EntityCategory out;
        out.mHelper.mRules=this;
        out.mSet.Add(U(std::strlen(name)));out.mSet.Add(128+U(name[0]));
        return out;
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint body{"actor",&rules};
    RWeaponBlueprint bp{"weapon",&rules};
    RProjectileBlueprint shell{"shell",&rules};
    Sim sim;
    Unit u{&sim};
    CAiAttackerImpl attacker;
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        Check(!vm.Run(setup,"@weaponcreate"));
        lua_getglobal(L,"unit");
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        u.mConstant.mBlueprint=&body;sim.mRules=&rules;
        u.mAttacker=&attacker;attacker.mUnit=&u;
    }
    void Empty() {
        UnitWeapon w;
        Check(!w.mSim && !w.mBlueprint && !w.mProjectile && !w.mAttacker);
        Check(!w.mUnit && !w.mTask && !w.mTarget.mType && !w.mFlags7C);
        Check(w.mAimBone==-1 && !w.mEnabled && !w.mAimReady && !w.mHasFiringSolution &&
              w.mTrajectoryClear && w.mAimLabel.empty());
        w.mAttributes.SetDamageType("Large damage type to release");
    }
    void CategoryTrace(const EntityCategory& c) {
        Check(c.mHelper.mRules==&rules);
        Print(c.mSet.mFirstWord);
        for (auto word:c.mSet.mWords) Print(word);
        std::putchar('/');
    }
    void Run(const Sample& s) {
        u.mUnknown9B2=false;u.mVariable.mLayer=ELayer(s.layer);
        rules.reply=s.found?&shell:nullptr;
        bp.mInitiallyDisabled=s.disabled;bp.mManualFire=s.manual;bp.mValidateFiringTrajectory=s.validate;
        bp.mFiringRandomness=s.randomness;bp.mMaxRadius=s.radius;
        bp.mProjectileId.mName=s.path;bp.mDamageType=s.damage;bp.mLabel=s.name;
        bp.mTargetRestrictDisallow=s.deny;bp.mTargetRestrictOnlyAllow=s.allow;
        bp.mTargetPriorities.assign(names,names+s.count);
        bp.mFireTargetLayerCaps.mLayers[ELayer(1)]=ELayer(s.mask);
        {
            UnitWeapon w(attacker,bp,int(s.index));
            Check(w.mSim==&sim && w.mBlueprint==&bp && w.mAttacker==&attacker && w.mUnit==&u);
            Check(w.mTask->mThread->mStage==&attacker.Stage() && w.mTask->mUnit==&u && w.mTask->mWeapon==&w);
            Print(U(w.mProjectile==&shell));Print(U(w.mTask->mThread->mWaiting));Print(U(u.mUnknown9B2));
            Print(w.mTarget.mType);Print(w.mFlags7C);Print(w.mFiringRandomness);Print(w.mIndex);
            Print(w.mAimBone);Print(w.mAttributes.mMaxRadiusSq);
            Print(U(w.mEnabled)+256*U(w.mAimReady)+65536*U(w.mHasFiringSolution)+(U(w.mTrajectoryClear)<<24));
            std::printf("[%s|%s]",w.AimLabel().c_str(),w.mAttributes.mDamageType.c_str());
            CategoryTrace(w.mTargetRestrictDisallow);CategoryTrace(w.mTargetRestrictOnlyAllow);
            for (const auto& c:w.mTargetPriorities) CategoryTrace(c);
            Check(CFireWeaponTask::InstanceCount()==1 && CScriptEvent::InstanceCount()==1);
        }
        attacker.Stage().Tick();
        Check(!CFireWeaponTask::InstanceCount() && !CScriptEvent::InstanceCount());
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace weaponcreate
int main(int argc,char** argv) { return weaponcreate::Cases<weaponcreate::Native>(argc,argv); }