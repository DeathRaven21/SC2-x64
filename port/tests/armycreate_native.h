#pragma once
#include "armycreate_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiPersonality.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace armycreate {
using namespace Moho;
inline void Register() {
    CArmyImpl::RegisterReflection();
    CAiBrain::RegisterReflection();
    CAiPersonality::RegisterReflection();
    auto& environment=GetGameColors().Environment();
    auto* L=environment.State();
    Require(!luaL_loadstring(L,palette) && environment.Push());
    Require(lua_setfenv(L,-2) && !lua_pcall(L,0,0,0));
}
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory all;
    RAbilityBlueprint ability{"power",this};
    RAbilityBlueprint* FindAbility(const RResId& id) override {
        Require(id.mName=="power");return &ability;
    }
    RUnitBlueprint a{"a",this},c{"c",this};
    BlueprintIndex<RUnitBlueprint> units;
    const EntityCategory& LookupCategory(const char*) const override { return all; }
    const BlueprintIndex<RUnitBlueprint>* Units() const override { return &units; }
    explicit Rules(U id) {
        all.mHelper.mRules=this;
        for (U n:{0,8,15}) all.mSet.Add(n);
        if (id%4) {
            a.mBlueprintOrdinal=id%8+23;
            c.mBlueprintOrdinal=id%8+3;
            units={{"a",&a},{"b",nullptr},{"c",&c}};
        }
    }
};
inline ArmyLaunchInfo Launch(U mask) {
    ArmyLaunchInfo command;
    for (U i=0;i<32;++i) if ((mask>>i)&1) command.mCommandSources.Add(i);
    return command;
}
struct World {
    ScriptState vm;
    Rules rules;
    STIMap map;
    CRandomStream rng;
    Sim sim;
    EntityDB db;
    LuaObject setup,options;
    LuaObject Global(const char* key) {
        auto* L=vm.Get();
        lua_getglobal(L,key);
        LuaObject result(L,-1);
        lua_pop(L,1);
        return result;
    }
    explicit World(const Sample& d):rules(d.id),map(d.width,d.height),rng(d.seed) {
        sim.mMap=&map;sim.mRandom=&rng;sim.mEntities=&db;
        sim.mRules=&rules;sim.mLua=vm.Get();
        sim.mArmies.resize(4);
        Require(!vm.Run(d.Init(),"@fixture"));
        setup=Global("setup");
        options=Global("options");
    }
    void Trace(const CArmyImpl& a) {
        Require(a.GetSim()==&sim && a.mBrain && a.mRecon && a.mEconomy && a.mStats &&
                a.mQueueOwner && a.mDispatchOwner && a.mInfluenceMap);
        const auto& c=a.mConstant;
        const auto& v=a.mVariable;
        Show(c.mIndex);Name(c.mArmyName.c_str());Name(c.mPlayerName.c_str());
        Show(c.mCivilian);Name(v.mPersonality.c_str());Show(v.mFaction);
        Show(v.mPlayerColor);Show(v.mPlayerColor2);Show(v.mArmyColor);
        for (auto n:v.mEconomy.mTotals) { Show(U(n));Show(U(n>>32)); }
        for (auto& value:v.mEconomy.mValues) for (int j=0;j<3;++j) Show(Bits(value[j]));
        Show(v.mUnknown54);Show(v.mUnknownB8);
        for (auto* set:{&v.mSets[1],&v.mSetC0,&v.mCategories[0].mSet,&v.mCategories[1].mSet})
            Show(set->mWords[0]);
        for (int i=0;i<8;++i) {
            auto& grid=c.mGrids[i];
            Require(grid==a.mRecon->Grid(EIntel(i+1)));
            Show(grid ? grid->Step():0);
        }
        Show(a.mResearch.size());Show(a.mFirstUnitOrdinal);Show(a.mLastUnitOrdinal);
        Show(a.mUnitSets.size());Show(Bits(a.UnitCap()));Show(a.IgnoreUnitCap());
        Show(Bits(v.mPoint164.x));Show(Bits(v.mPoint164.y));Show(v.mUnknown16C);
        Show(Bits(v.mUnknown170));Show(Bits(v.mPoint174.x));Show(Bits(v.mPoint174.y));
        for (float f:v.mValues17C) Show(Bits(f));
        Show(a.LandPathCap());Show(a.SeaPathCap());Show(a.CombinedPathCap());
        auto* pool=a.FindPlatoon("ArmyPool");
        Require(pool && a.mPlatoons.size()==1 && pool->GetSquad(ESquadClass(0)));
        Name(pool->mTemplateName.c_str());Name(pool->mUniqueName.c_str());
        auto* stat=a.mStats->Find("Units_Active");
        Require(stat);
        Show(stat->mType.load());Show(stat->mValue.load());
        Show(v.mAbilities.size());
        if (!v.mAbilities.empty()) {
            auto& item=v.mAbilities[0];
            Require(item.mBlueprint==&rules.ability);
            Name(item.mName.c_str());Show(item.mRemainingUses);Show(item.mMaxUses);
        }
        Show(CAiBrain::InstanceCount());Show(CPlatoon::InstanceCount());
        Show(lua_gettop(vm.Get()));
        std::putchar('\n');
    }
};
} // namespace armycreate
