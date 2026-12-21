#include "econevent_fixture.h"
#include "../src/moho/EconomyEvent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
extern "C" {
#include <lua.h>
}

namespace econevent {
using namespace Moho;
struct Army final : SimArmy {
    CEconomy economy;
    CArmyStats* GetStats() override { std::abort(); }
    Sim* GetSim() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    CAiBrain* GetBrain() const override { return nullptr; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Army army;
    Unit unit{&sim};
    CTaskStage stage;
    CTaskThread* thread=new CTaskThread(&stage);
    std::unique_ptr<CEconomyEvent> event;
    Native(const Trial& t) {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@event"));
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_pop(L,1);
        sim.mLua=L;unit.mArmy=&army;
        {
            CEconomyEvent blank;
            Check(!blank.mSet && !blank.mRequest && !blank.mUnit.Get() && !blank.mRemaining);
            blank.mUnit.Set(&unit);
            blank.Tick();
        }
        LuaObject callback;
        if (t.mode) {
            lua_getglobal(L,t.mode==1 ? "progress":"absent");
            callback=LuaObject(L,-1);lua_pop(L,1);
        }
        event=std::make_unique<CEconomyEvent>(unit,t.energy,t.mass,t.seconds,callback);
        Check(event->Wait(thread)!=nullptr);
        Check(event->Table().State());
    }
    void State() {
        Show(event->mRemaining);Show(event->mDuration);Show(event->mSet);Show(thread->mWaiting);
        Show(event->mRequest!=nullptr);
        for (int j=0;j<3;++j) {
            Show(Bits(event->mCost[j]));
            if (event->mRequest) {
                Show(Bits(event->mRequest->mRequested[j]));
                Show(Bits(event->mRequest->mAvailable[j]));
            }
            Show(Bits(unit.mUnitVariable.mEconomy[1][j]));
            Show(Bits(unit.mUnitVariable.mEconomy[2][j]));
        }
        Show(army.economy.mRequests.Empty());
    }
    void Tick(U mode) {
        if (event->mRequest) {
            auto& v=event->mRequest->mAvailable;
            v=event->mCost;
            if (mode<2) v[mode]-=.125f;
            if (mode==3) {v[0]+=1;v[1]+=2;}
            v[2]=.25f;
        }
        TickUnitEconomyEvents(unit);
    }
    void Drop() {
        event.reset();
        Check(unit.mEconomyEvents.empty() && army.economy.mRequests.Empty());
        for (int j=0;j<3;++j) Show(Bits(unit.mUnitVariable.mEconomy[2][j]));
        lua_getglobal(L,"log");std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace econevent
int main(int argc,char** argv) { return econevent::Run<econevent::Native>(argc,argv); }
