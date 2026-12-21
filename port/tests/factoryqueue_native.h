#pragma once
#include "factoryline_native.h"
#include "factoryqueue_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/IssueCommand.h"
#include "../src/moho/UnitEconomyLua.h"
#include "gpg/Archive.h"

namespace production {
using namespace Moho;
struct Driver : Native {
    LuaInitGroups groups;
    UnitEconomyBindings methods{groups};
    Driver() {
        UNIT_RegisterBlueprintReflection();
        gpg::SER_RunHelpers();
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"unit_methods");
        Check(!vm.Run(setupQueue,"@production"));
    }
    void Test(const Sample& sample) {
        Produce(Plan{},sample.type,[](NavigationManager&) {},[](NavigationManager&,Unit&) {});
    }
    template<class Prepare,class Inspect>
    void Produce(const Plan& plan,U type,Prepare prepare,Inspect inspect) {
        NavigationManager manager;
        CCommandDB commands(&sim);
        sim.mCommandManager=&commands;
        sim.mGroupPlanner=&manager;sim.mSync.Init();
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("ai_InstaBuild")).Get(sim)=plan.instant;
        bp.mGeneral.mUseInitialRally=plan.rally;
        bp.mEconomy.mInitialRallyX=1.25f;bp.mEconomy.mInitialRallyZ=6;
        part.mGeneral.mCommandCaps=RULEUCC_Move;
        bp.mEconomy.mBuildRate=plan.rate;
        part.mEconomy.mBuildTime=plan.time;
        part.mPhysics.mMotionType=ERuleBPUnitMovementType(type);
        part.mEconomy.mEnergyValue=plan.energy;part.mEconomy.mMassValue=plan.mass;
        auto& cash=economy.mTotals.mValues[0];cash={};
        prepare(manager);
        VTransform pose{{1,0,0,0},{12,4,plan.originZ}};
        SUnitCreationData data{army,bp,pose,1,nullptr,true};
        auto* builder=service.CreateUnit(data);
        Check(builder && builder->mBuilder && builder->mBuilder->IsEnabled());
        Show(builder->GetId().value);
        auto* rally=builder->mBuilder->At(0);Check(bool(rally)==plan.rally);
        if (rally) {
            Show(rally->mConstant.mId);Show(rally->mVariable.mType);
            auto p=rally->mVariable.mTarget.mPosition;Show(Raw(p.x));Show(Raw(p.y));Show(Raw(p.z));
        }
        CommandUnits selection;
        selection.Insert(builder);
        SUnitCommand order(UNITCOMMAND_BuildFactory);
        order.mId=int(plan.id);order.mBlueprint=&part;
        order.mUnknown70=order.mUnknown74=int(plan.quantity);
        auto* command=UNIT_IssueCommand(sim,order,selection,true,UNIT_CanIssueCommand);
        Check(command && builder->mCommandQueue->Front()==command);
        auto& output=army.mUnitSets[1].mMembers;
        for (U i=0;i<plan.buildTicks;++i) {
            if (i==plan.funded) cash={plan.availableEnergy,plan.availableMass,0};
            if (plan.cancel && !output.empty()) builder->mCommandQueue->Clear();
            UpdateUnitEconomy(*builder);
            sim.mTaskStage.Tick();
            Show(Raw(cash.mEnergy));Show(Raw(cash.mMass));
            Show(command->mUnknown14B);Show(command->mVariable.mUnknown64);
            Show(builder->mEconomy.mConsumptionActive);Show(output.size());
            for (auto* entity:output) {
                auto* item=entity->AsUnit();Check(item && item->mRelatedUnit.Get()==builder);
                auto* front=item->mCommandQueue->Front();
                Check(!front || front==rally);
                Show(front!=nullptr);Show(item->HasState(UNITSTATE_BlockCommandQueue));
                Show(item->GetId().value);Show(item->IsBeingBuilt());Show(Raw(item->mVariable.mUnknown64));
            }
            if (!builder->mCommandQueue->Front()) break;
        }
        Check(output.size()==(plan.cancel?1:plan.quantity) && !builder->mCommandQueue->Front());
        // A cancelled single item is reimbursed. Cancelling a multi-count
        // order retains the cost of the first item.
        U charged=plan.cancel ? U(plan.quantity>1):plan.quantity;
        auto energyCost=plan.excluded?plan.energy:plan.energy*plan.energyScale;
        auto massCost=plan.excluded?plan.mass:plan.mass*plan.massScale;
        Check(cash.mEnergy==plan.availableEnergy-charged*energyCost);
        Check(cash.mMass==plan.availableMass-charged*massCost);
        for (auto* entity:output) {
            auto* u=entity->AsUnit();
            Check(bool(u->mCommandQueue->Front())==bool(!plan.cancel && rally && u->HasUnitMotion()));
        }
        Show(Raw(command->mVariable.mUnknown6C));Show(Raw(command->mVariable.mUnknown68));
        inspect(manager,*output[0]->AsUnit());
        while (!output.empty()) {
            auto* unit=output[0]->AsUnit();Check(unit && unit->IsBeingBuilt()==plan.cancel);
            Check(service.Retire(*unit));db.mDeferred.clear();
        }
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
} // namespace production
