#include "projectile_world.h"
#include "weaponlua_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/WeaponLua.h"
#include "../src/moho/UnitWeapon.h"

namespace projlaunch {
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native : NativeWorld {
    LuaInitGroups groups;
    CategoryLuaBindings categories{groups};
    UnitWeaponLuaBindings methods{groups,&sim};
    Rules rules;
    RWeaponBlueprint blueprint{"weapon",&spec};
    CAiAttackerImpl attacker;
    std::unique_ptr<UnitWeapon> weapon=std::make_unique<UnitWeapon>();
    Native() {
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.core.Apply(L);
        lua_settop(L,0);
        EntityCategory category;
        category.mSet.Add(3);category.mSet.Add(99);
        MakeLuaCategory(L,category).PushArgument(L);
        lua_setglobal(L,"cat");
        groups.sim.Apply(L);
        lua_settop(L,0);
        Unit::RegisterReflection();
        Check(!vm.Run(basic,"@weaponlua"));
        auto& w=*weapon;
        lua_getglobal(L,"weapon");
        Check(w.CScriptObject::Attach(LuaObject(L,-1)));
        lua_getglobal(L,"unit");
        Check(owner.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mRules=&rules;
        owner.mVariable.mLayer=LAYER_Land;
        owner.mArmy=teams;
        owner.mAttacker=&attacker;
        blueprint.mManualFire=true;
        blueprint.mBlueprintOrdinal=1;
        shot.mBlueprintOrdinal=2;
        w.mSim=&sim;w.mBlueprint=&blueprint;w.mUnit=&owner;
        w.mEnabled=w.mAimReady=w.mTrajectoryClear=true;
        w.mTask=std::make_unique<CFireWeaponTask>(w);
    }
    ~Native() {
        owner.mAttacker=nullptr;
        weapon.reset();
        Check(!vm.Run("assert(weapon:BeenDestroyed())","@expired"));
    }
    void Step(U i,const std::string& script) {
        auto& w=*weapon;
        w.mProjectile=&shot;
        w.mTask->mTicks=int(i%45);
        auto& a=w.mAttributes;
        a.mCriticalChance=float(i)/32;
        a.mCriticalDamageMultiplier=1+float(i%23)/4;
        owner.mVariable.mTransform28.position.x=float(i%17);
        sim.mFocusArmy=i%3 ? ~0u : 0;
        owner.mUnknown9B2=false;
        Check(!vm.Run(script.c_str(),"@step"));
        Show(U(w.mTargetPriorities.size()));
        for (auto& c:w.mTargetPriorities)
            for (auto word:c.mSet.mWords) Show(word);
        for (auto f:{a.mCriticalChance,a.mCriticalDamageMultiplier,a.mDamage,a.mDamageRadius,
                     a.mFiringTolerance,a.mRateOfFire,a.mMinRadius,a.mMaxRadius,a.mMinRadiusSq,
                     a.mMaxRadiusSq,a.mMaxHeightDiff,a.mRequiresEnergy,a.mRequiresMass,
                     a.mStunChance,a.mStunDuration,a.mOffset.x,a.mOffset.y,a.mOffset.z,w.mFiringRandomness})
            Show(Bits(f));
        Show(w.mProjectile==&shot);
        Show(U(sim.mSounds.size()));
        for (auto& s:sim.mSounds) {
            std::printf(" {%s}",s.mName.c_str());Show(s.mKind);Poses(&s.mPosition,3);
        }
        sim.mSounds.clear();
        lua_getglobal(L,"result");
        SampleOutput(a.mDamageType.c_str(),w.mAimLabel.c_str(),w.mFlags7C,w.mEnabled,
                     w.mAimBone,owner.mUnknown9B2,lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace projlaunch
int main(int argc,char** argv) { return projlaunch::Run<projlaunch::Native>(argc,argv); }