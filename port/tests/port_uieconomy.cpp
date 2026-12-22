#include "../src/moho/UIEconomyLua.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/ScriptState.h"
#include "uieconomy_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uieconomy {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 7; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    UserArmy armies[3];
    std::unique_ptr<UserFrameReceiver> frames;
    UIEconomyLua host{view};
    LuaInitGroups groups;
    UIEconomyBindings bindings{groups,host};
    ScriptState vm;
    Native() {
        orders.rules=&rules;
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    std::string Run(Trial t) {
        if (t.i==1) host.Register(vm.Get());
        if (!t.Session()) {
            frames.reset();
            Check(!view.frames);
        } else if (!frames) {
            frames=std::make_unique<UserFrameReceiver>(orders,32,32);
            frames->Player().armies={armies,armies+1,armies+2,nullptr};
        }
        view.army=t.Focus();
        for (U a=0;a<3;++a) {
            auto& totals=armies[a].mVariable.mEconomy;
            for (U k=0;k<3;++k)
                totals.mTotals[k]=t.Word(a,2*k)|(std::uint64_t(t.Word(a,2*k+1))<<32);
            for (U k=0;k<15;++k) totals.mValues[k/3][k%3]=Number(t.Word(a,k+6));
            armies[a].mVariable.mUnknown54=t.Sharing(a);
        }
        auto* L=vm.Get();
        Check(!vm.Run(script,"@fixture") && !lua_gettop(L));
        lua_getglobal(L,"result");
        auto text=std::string(lua_tostring(L,-1));
        lua_pop(L,1);
        return text;
    }
    U Read(const char* name) {
        auto* L=vm.Get();
        lua_getglobal(L,name);
        Check(lua_type(L,-1)==LUA_TNUMBER);
        U bits=Bits(lua_tonumber(L,-1));
        lua_pop(L,1);
        return bits;
    }
};
} // namespace uieconomy
int main(int argc,char** argv) { return uieconomy::Cases<uieconomy::Native>(argc,argv); }
