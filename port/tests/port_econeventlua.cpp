#include "econeventlua_fixture.h"
#include "../src/moho/EconomyEvent.h"
#include "../src/moho/EconomyEventLua.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
extern "C" {
#include <lua.h>
}

namespace econeventlua {
using namespace Moho;
struct Army final : SimArmy {
    CEconomy economy;
    CArmyStats* GetStats() override { std::abort(); }
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    LuaInitGroups groups;
    EconomyEventLuaBindings bindings{groups};
    Sim sim;
    Army army;
    Unit unit{&sim};
    Native() {
        gpg::SER_RunHelpers();
        CScriptObject::Register(L);
        for (auto* form=groups.sim.First();form;form=form->Next())
            std::printf("%s [%s] [%s]\n",form->Name(),form->Category(),form->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run("probe=EconomyEventIsDone");
        Run(source);
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mLua=L;
        unit.mArmy=&army;
        // Lua removal may invalidate the current event during its callback.
        Run("local x; x=CreateEconomyEvent(unit,0,0,0.1,function() RemoveEconomyEvent(nil,x) end)");
        TickUnitEconomyEvents(unit);
        Check(unit.mEconomyEvents.empty() && army.economy.mRequests.Empty());
        // A unit script can create and remove events from a running thread.
        Run("coroutine.wrap(function() "
            "local x=CreateEconomyEvent(unit,0,0,0.1) "
            "assert(getmetatable(x)==moho.EconomyEvent and not EconomyEventIsDone(x)) "
            "RemoveEconomyEvent(unit,x) end)()");
        Check(unit.mEconomyEvents.empty() && army.economy.mRequests.Empty());
        // The compact x86 loader cannot unwind a C++ exception raised by
        // calling a nonfunction. Native progress suppresses that script error.
        Run("bad=CreateEconomyEvent(unit,0,0,0.1,true)");
        TickUnitEconomyEvents(unit);
        Run("assert(EconomyEventIsDone(bad)); RemoveEconomyEvent(unit,bad)");
        Run("assert(not pcall(CreateEconomyEvent,{})); assert(not pcall(RemoveEconomyEvent,nil,unit))");
    }
    void Run(const std::string& s) {
        if (vm.Run(s,"@event")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(lua_gettop(L)==0);
    }
    void Step(U kind) {
        for (auto& link:unit.mEconomyEvents) {
            auto* e=link.Get();
            if (kind && e->mRequest) e->mRequest->mAvailable=e->mCost;
        }
        TickUnitEconomyEvents(unit);
        for (auto& link:unit.mEconomyEvents) {
            auto* e=link.Get();
            Show(Bits(e->mCost[0])); Show(Bits(e->mCost[1]));
            Show(e->mRemaining); Show(e->mDuration); Show(bool(e->mRequest));
        }
    }
    void Clear() {
        Check(unit.mEconomyEvents.empty() && unit.mLifecycle->mOwnedEvents.empty());
        Check(army.economy.mRequests.Empty());
        lua_getglobal(L,"log");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace econeventlua
int main(int argc,char** argv) {
    return econeventlua::Run<econeventlua::Native>(argc,argv);
}
