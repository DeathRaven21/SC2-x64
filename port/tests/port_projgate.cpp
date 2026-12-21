#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ProjectileCollision.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Shield.h"
#include "../src/moho/SimArmy.h"
#include "projgate_fixture.h"
extern "C" {
#include <lua.h>
}

namespace projgate {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory values[6];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        return values[Category(name)];
    }
};
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RProjectileBlueprint bp{"shot",&rules},other{"object",&rules};
    CRandomStream rng;
    Army armies[3];
    EntityDB database;
    Sim sim;
    Projectile shot;
    Entity plain{&sim};
    std::unique_ptr<Shield> shield;
    Native() {
        sim.mEntities=&database;
        sim.mRules=&rules;
        sim.mRandom=&rng;
        sim.mLua=L;
        shield=std::make_unique<Shield>(sim);
        Check(database.mEntitySets.mNext==&shield->mSeen);
        for (U i=0;i<3;++i) armies[i].mConstant.mIndex=i;
        bp.mBlueprintOrdinal=0;other.mBlueprintOrdinal=1;
        shot.mSim=&sim;
        shot.mConstant.mEntity={0x30000001};shot.mConstant.mBlueprint=&bp;
        CScriptObject::Register(L);lua_settop(L,0);
        Check(!vm.Run(setup,"@projgate"));
        lua_getglobal(L,"projectile");
        Check(shot.CScriptObject::Attach(LuaObject(L,-1)));
        lua_getglobal(L,"target");
        Check(shield->CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        for (Entity* e:{&plain,static_cast<Entity*>(shield.get())}) {
            e->mVariable.mTransform28.position={7,3,9};
            e->mConstant.mEntity={0x30000002};
            e->mConstant.mBlueprint=&other;
        }
    }
    ~Native() {
        shield.reset();
        Check(database.mEntitySets.Empty());
    }
    void Step(const Case& v) {
        rng=CRandomStream(v.seed);
        for (U i=0;i<6;++i) {
            auto& set=rules.values[i].mSet;
            set.ResetStorage();
            for (U j=0;j<2;++j) if (v.mask[j]&(1u<<i)) set.Add(j);
        }
        Entity& e=v.kind==3&&!v.shield ? plain:static_cast<Entity&>(*shield);
        shot.mArmy=v.from<3?armies+v.from:nullptr;
        e.mArmy=armies+v.to;
        auto& partners=e.mArmy->mVariable.mSets[ALLIANCE_Ally];
        partners.ResetStorage();
        if (v.ally) partners.Add(v.from);
        shot.mCollideFriendly=v.friendly;
        shot.mTrackTarget=v.locked;
        bp.mPhysics.mTrackTarget=v.tracking;
        bp.mPhysics.mMustHitAssignedTarget=v.must;
        shot.mTarget.mType=v.target==3?1:v.target;
        shot.mTarget.mPosition={1,2,4};
        shot.mTarget.mEntity.Set(v.target==1?&e:nullptr);
        e.mUnknown1D8=v.kind;
        e.mUnknown2B4=v.allowed;
        shield->mReflectChance=v.chance;
        shield->mSeen.mMembers.ResetStorage();
        Check(!vm.Run(v.script.c_str(),"@input"));
        Show(TrackedEntity(shot)==&e);
        auto point=ProjectileTargetPosition(shot);
        Show(Bits(point.x));Show(Bits(point.y));Show(Bits(point.z));
        for (int i=0;i<2;++i) Show(ProjectileCollides(shot,e));
        Show(rng.mTwister.mIndex);Show(U(shield->mSeen.mMembers.size()));
        lua_getglobal(L,"result");std::printf(" [%s]",lua_tostring(L,-1));lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace projgate
int main(int argc,char** argv) {return projgate::Cases<projgate::Native>(argc,argv);}