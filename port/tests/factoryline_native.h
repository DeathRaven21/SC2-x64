#pragma once
#include "unitspawn_native.h"
#include "factoryline_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/FactoryBuild.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/UnitEconomy.h"

namespace factoryline {
using namespace Moho;
struct Factory : CommandTaskFactory { using CommandTaskFactory::FactoryBuild; };

struct Native : unitspawn::Native {
    RUnitBlueprint part{"output",&rules};
    Factory factory;
    CEconomy economy;
    gpg::BitArray2D reserved{32,32};
    Native() {
        Check(!vm.Run(buildScript,"@production"));
        SIM_RegisterVariables();
        occupancy.reserved=&reserved;
        army.economy=&economy;economy.mSim=&sim;economy.mArmyIndex=0;
        army.mVariable.mCategories[1].mSet.Add(1);
        army.mUnitSets.resize(2);
        sim.mCommandTasks=&factory;

        rules.mask=1u<<unitspawn::Key("FACTORY");
        bp.mEconomy.mBuildable.mSet.Add(1);
        bp.mEconomy.mBuildableCategory.resize(1);
        bp.mPhysics.mMotionType=RULEUMT_None;
        bp.mGeneral.mUseInitialRally=false;
        part.mBlueprintOrdinal=1;
        part.mSource=bp.mSource;part.mScriptModule=bp.mScriptModule;part.mScriptClass=bp.mScriptClass;
        part.mDefense.mHealth=80;part.mDefense.mMaxHealth=100;part.mGeneral.mCapCost=1;
        part.mSizeX=2;part.mSizeY=3;part.mSizeZ=4;
        part.mAverageDensity=part.mFallingDensity=part.mInertiaTensorX=part.mInertiaTensorY=part.mInertiaTensorZ=1;
        part.mPhysics.mFuelUseTime=40;part.mNavigation.mRadius=.5f;
        part.mNavigation.mFootprintSizeX=1;part.mNavigation.mDisableOnKilled=true;
        part.mTransport.mStorageSlots=7;
    }
    void Test(const Sample& sample) {
        Order order;
        NavigationManager manager;
        sim.mGroupPlanner=&manager;sim.mSync.Init();
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("ai_InstaBuild")).Get(sim)=order.instant;
        bp.mEconomy.mBuildRate=order.rate;bp.mBuild.mFinishBuildAnimDelay=order.delay;
        part.mEconomy.mBuildTime=order.seconds;
        part.mPhysics.mMotionType=ERuleBPUnitMovementType(sample.type);
        VTransform pose{{1,0,0,0},{12,4,12}};
        SUnitCreationData data{army,bp,pose,1,nullptr,true};
        auto* builder=service.CreateUnit(data);
        Check(builder && builder->mBuilder && builder->mBuilder->IsEnabled());
        Show(builder->GetId().value);
        CUnitGetBuiltTask parent;
        parent.mUnit=builder;parent.mSim=&sim;
        std::unique_ptr<CCommandTask> command(factory.FactoryBuild(parent,part,nullptr,nullptr));
        auto& task=static_cast<CFactoryBuildTask&>(*command);
        Unit* built=nullptr;
        for (U i=0;i<24;++i) {
            bool active=order.Active(i);
            if (builder->mEconomy.mConsumptionActive!=active) SetUnitConsumption(*builder,active);
            UpdateUnitEconomy(*builder);
            Show(Raw(builder->mEconomy.mConsumptionFraction));
            if (order.Busy(i)) builder->mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Busy;
            else builder->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_Busy);
            int result=task.Execute();
            Show(result);Show(task.mUnknown24);
            auto& activeUnits=army.mUnitSets[1].mMembers;
            Check(activeUnits.size()==1);
            built=activeUnits[0]->AsUnit();
            Check(built && built->mRelatedUnit.Get()==builder);
            Show(built->GetId().value);Show(built->IsBeingBuilt());Show(Raw(built->mVariable.mUnknown64));
            Show(Raw(built->mVariable.mUnknown1C[0]));Show(Raw(builder->mUnitVariable.mUnknown2C[3]));
            Show(builder->mBuildTarget.Get()==built);
            Show(bool(built->mUnitMotion));Show(bool(built->mNavigationAgent));
            if (result<0) break;
        }
        Check(task.mUnknown24==4 && built && !built->IsBeingBuilt());
        command.reset();Show(parent.mResult);Show(ActiveUnitInstances());
        Check(service.Retire(*built));db.mDeferred.clear();
        Check(service.Retire(*builder));db.mDeferred.clear();
        Check(!service.ActiveCount() && economy.mRequests.Empty() && !ActiveUnitInstances());
        Check(db.mEntitySets.Empty() && sim.mDirty.Empty());
        sim.mStage958.Tick();sim.mTaskStage.Tick();
        for (auto& stage:army.stages) stage.Tick();
        sim.mGroupPlanner=nullptr;
        lua_settop(L,0);lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace factoryline
