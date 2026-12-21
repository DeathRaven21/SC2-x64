#include "../src/moho/ArmyStats.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/CommandUnits.h"
#include "../src/moho/Damage.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "unitdebug_fixture.h"
extern "C" {
#include <lua.h>
}

namespace unitdebug {
using namespace Moho;
struct Army : SimArmy {
    CArmyStats stats;
    CEconomy economy;
    CEconomy* GetEconomy() override { return &economy; }
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
};
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    RUnitBlueprint bp{"unitdebug",&spec};
    Army army;
    Unit units[3];
    CUnitMotion motion[3];
    Native() {
        SIM_RegisterVariables();
        sim.mLua=L;
        CScriptObject::Register(L);
        {
            CDamage damage(sim);
            Check(CDamage::InstanceCount()==1);
        }
        Check(!CDamage::InstanceCount());
        Check(!vm.Run(setup,"@setup"));
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mSim=&sim;
            unit.mStatsName=statsNames[j];
            unit.mConstant.mBlueprint=&bp;
            unit.GetAttributes().mValues[9]=32.f+j;
            unit.GetAttributes().mValues[10]=11.5f*j;
            unit.mConstant.mEntity.value=j+1;
            lua_getglobal(L,("u"+std::to_string(j)).c_str());
            Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
            unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(j==1 ? 2:1);
            unit.mGuardState->goalMargin=24.f;
            float p[10]={2,1,1,1,1,1,1,1,1,1};
            PhysBodyParameters parameters;
            std::memcpy(&parameters,p,sizeof(parameters));
            unit.mBody=std::make_unique<SPhysBody>(nullptr,parameters);
            motion[j].mUnit=&unit;
            if (j!=2) unit.mUnitMotion=motion+j;
        }
    }
    ~Native() {
        // The offline original has no CRT unwinder for a failing Lua call.
        Check(!vm.Run("function import() return {ApplyBuff=function() error('buff failed') end} end","@error"));
        sim.mConsole.mCheatsEnabled=true;
        CommandUnits selection;
        selection.Insert(&units[0]);
        SIM_ExecuteCommand(sim,"ForrestsCane",{nullptr,nullptr,&selection});
        auto& messages=sim.mConsole.mMessages;
        Check(messages.size()==2 && messages.back().find("buff failed")!=std::string::npos);
        Check(!lua_gettop(L));
        for (auto& unit:units) unit.mUnitMotion=nullptr;
    }
    void Run(const Sample& s) {
        CommandUnits selection;
        for (U j=0;j<3;++j) {
            units[j].mVariable.mLayer=ELayer(s.layer);
            units[j].mVariable.mUnknown114=s.building && j==1;
            units[j].mVariable.mUnknown115=s.dead && j==0;
            if (j<s.n) {
                Entity* e=units+(j+s.first)%3;
                auto& members=selection.mMembers;
                members.InsertRange(members.end(),&e,&e+1);
            }
        }
        sim.mConsole.mCheatsEnabled=s.cheats;
        Check(!vm.Run("result=''","@reset"));
        SIM_ExecuteCommand(sim,s.command.c_str(),{nullptr,nullptr,&selection});
        for (U j=0;j<3;++j) {
            units[j].mArmy=&army;
            Check(army.stats.GetItem(DebugPath(j).c_str()));
        }
        SIM_ExecuteCommand(sim,s.debug,{nullptr,nullptr,&selection});
        SIM_ExecuteCommand(sim,s.economy,{nullptr,nullptr,&selection});
        for (U j=0;j<3;++j) {
            units[j].mArmy=nullptr;
            Emit(units[j].EnsureLifecycle().mUnknown9AA);
            Emit(army.stats.GetItem(DebugPath(j).c_str(),false)!=nullptr);
            auto& state=units[j].mEconomy;
            Emit(state.mConsumptionActive);Emit(state.mProductionActive);
            auto* request=state.mRequest.get();
            Emit(request!=nullptr);
            if (request) {
                Emit(Bits(request->mRequested[0]));Emit(Bits(request->mRequested[1]));
            }
        }
        for (auto& message:sim.mConsole.mMessages) std::printf("[%s]",message.c_str());
        sim.mConsole.mMessages.clear();
        for (U j=0;j<3;++j) {
            Emit(units[j].mVariable.mLayer);
            for (auto v:{motion[j].mVelocity,motion[j].mPreviousVelocity,units[j].mBody->mVelocity}) {
                Emit(Bits(v.x));Emit(Bits(v.y));Emit(Bits(v.z));
            }
        }
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        lua_getglobal(L,"result");
        std::printf("[%s]\n",lua_tostring(L,-1));lua_pop(L,1);
        Check(!lua_gettop(L) && !CDamage::InstanceCount());
    }
};
} // namespace unitdebug

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return unitdebug::Cases<unitdebug::Native>(argc,argv);
}
