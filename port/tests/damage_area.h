#pragma once
#include "damagearea_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Damage.h"
#include "../src/moho/Entity.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
extern "C" {
#include <lua.h>
}

namespace damagearea {
using namespace Moho;
struct Army final : SimArmy {
    CArmyStats stats;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
};
struct Rules final : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 3; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"NOSPLASHDAMAGE"));
        return category;
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    SpatialDB db{32,32};
    STIMap map{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy space{map,mask,mask,&db};
    gpg::fastvector_n<SpatialHit,4> hits;
    Sim sim;
    Army armies[2];
    Rules rules;
    RUnitBlueprint bp{"unaffected",&rules};
    Entity objects[n];
    Entity* Obj(U i) { return i<n ? objects+i:nullptr; }
    Native() {
        sim.mLua=L;sim.mOccupancy=&space;sim.mRules=&rules;
        CScriptObject::Register(L);
        Check(!vm.Run(setup,"@setup"));
        rules.category.mSet.Add(3);bp.mBlueprintOrdinal=3;
        for (U i=0;i<2;++i) armies[i].mConstant.mIndex=i;
        for (U i=0;i<n;++i) {
            auto& e=objects[i];e.mSim=&sim;e.mConstant.mEntity.value=i+1;
            if (i==7) e.mConstant.mBlueprint=&bp;
            lua_getglobal(L,("e"+std::to_string(i)).c_str());
            Check(e.CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
            e.mSpatial=std::make_unique<EntitySpatialState>();
            e.mSpatial->entry=std::make_unique<SpatialEntry>(db,Flags(i),&e);
        }
    }
    void Configure(const Scene& scene) {
        for (U j=0;j<2;++j) {
            auto& set=armies[j].mVariable.mSets[ALLIANCE_Ally];
            set.ResetStorage();
            for (U i=0;i<2;++i) if ((scene.mask>>(6+2*j+i))&1) set.Add(i);
        }
        for (U j=0;j<n;++j) {
            auto& e=objects[j];
            auto& s=scene.shapes[j];
            auto& spatial=*e.mSpatial;
            if (j!=13) spatial.collision=std::make_unique<DColPrimSphere>(s,Vec{});
            spatial.bounds=draw::Enclose(s);
            e.mVariable.mTransform28.position=s.center;
            e.mArmy=j%5 ? armies+(j&1):nullptr;
            e.mVariable.mUnknown115=(j==2 && (scene.mask&16));
            spatial.entry->Update(spatial.bounds);
        }
        sim.mShields.clear();
        for (U j:{22,23,23,24,25,13}) RegisterShield(sim,Obj(j));
        if (scene.mask&32) UnregisterShield(sim,Obj(23));
        Check(sim.mShields.size()==(scene.mask&32?4u:6u));
        Check(!vm.Run("result=''","@step"));
    }
    void Step(const Scene& s) {
        Configure(s);
        {
            CDamage d(sim);
            lua_settop(L,0);
            d.mMethod=CDamage::EMethod(s.method);
            if (s.source<3) d.mInstigator.Set(Obj(s.source));
            d.mTarget.Set(Obj(2));
            d.mOrigin=s.origin;d.mMinMaxRadius={s.inner,s.outer};
            d.mAmount=s.amount;d.mType="splash";
            d.mDamageFriendly=s.friendly;d.mDamageNeutral=s.neutral;d.mDamageSelf=s.self;
            space.QueryRing(s.origin,s.inner,s.outer,hits);
            for (auto& h:hits)
                std::printf("%u:%u:%x ",h.entity->mConstant.mEntity.value,h.type,Bits(h.value));
            if (s.method==1 && s.amount<=0) {
                Check(!d.Apply(sim));
                lua_getglobal(L,"result");
                Check(lua_isstring(L,-1) && !*lua_tostring(L,-1));
                lua_pop(L,1);
                sim.mShields.clear();
            }
            U count=d.Apply(sim);
            lua_getglobal(L,"result");
            std::printf("%u [%s]\n",count,lua_tostring(L,-1));
            lua_pop(L,1);
        }
        Check(!lua_gettop(L) && !CDamage::InstanceCount());
    }
};
} // namespace damagearea
