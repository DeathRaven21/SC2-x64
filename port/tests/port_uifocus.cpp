#include "../src/moho/UIFocusLua.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Log.h"
#include "uifocus_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uifocus {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Log final : gpg::LogTarget {
        void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
            logged=text;
        }
    } log;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    UserUnit widget;
    UserWorldInput input{world,services,widget};
    SSTIArmyVariableData armies[3];
    LuaInitGroups groups;
    UIFocusBindings bindings{groups,orders};
    ScriptState vm;
    Native() {
        orders.armies={armies,armies+1,armies+2,nullptr};
        gpg::GetLogBuffer()->AddTarget(&log);
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    int Focus() const { return driver.mFocusArmy; }
    std::string Run(Trial t) {
        if (t.i==1) RegisterUIFocusLua(vm.Get(),orders);
        view.army=t.Focus();
        commands.mSource=t.Client();
        input.selection.allowFocusChange=t.Allow();
        input.selection.debugAllowed=t.Debug();
        view.pointerX=t.Position(0);
        view.pointerY=t.Position(1);
        driver.mPendingSince=1;
        driver.mFocusArmy=-9;
        auto* L=vm.Get();
        Check(!vm.Run(t.Script(),"@fixture") && !lua_gettop(L));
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
} // namespace uifocus
int main(int argc,char** argv) { return uifocus::Cases<uifocus::Native>(argc,argv); }
