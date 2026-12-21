#pragma once
#include "ai_brain_lua.h"
#include "influence_host.h"
#include "aicondthreat_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>

namespace aicondthreat {
using namespace aibrain64;
struct Native : influence::Map {
    Catalog rules;
    Sim sim;
    CAiBrain brain,other;
    Army army{brain,&sim},target{other,&sim};
    ScriptState vm;
    STIMap terrain{128,128};
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishBase base;
    AiSkirmishConditionStatus status;
    Native() {
        sim.mMap=&terrain;
        sim.mLua=vm.Get();
        sim.mArmies.resize(4);
        for (U i=1;i<=3;++i) army.mVariable.mSets[i==1 ? 1:2].Add(i);
        Init(sim,army);
        brain.mCommandSpending=&strategy;
        strategy.mBases["home"]=&base;
        status.mBase="home";
    }
    ~Native() {
        brain.mCommandSpending=nullptr;
        army.mInfluenceMap=nullptr;
    }
    bool Evaluate(Trial t,Point center,int kind) {
        target.mConstant.mIndex=t.Target();
        brain.mCurrentEnemy=t.Target()<0 ? nullptr:&target;
        base.mPosition=Position(center);
        auto& rule=status.mSpec;
        status.mType=rule.mConditionType=ESkirmishConditionType(kind);
        rule.mConditionIntegerOne=kind<41 ? t.Ring():t.Value();
        rule.mConditionIntegerTwo=t.Value();
        rule.mConditionStringOne=t.Type();
        rule.mConditionStringTwo=t.Second(kind);
        bool result=status.Evaluate(brain,nullptr);
        Require(!lua_gettop(vm.Get()));
        return result;
    }
};
} // namespace aicondthreat
