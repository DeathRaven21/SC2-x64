#include "../src/moho/UIState.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/UserUnit.h"
#include "../src/moho/UnitBlueprint.h"
#include "uimessage_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uimessage {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 7; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Console registry;
    SimConsoleContext view;
    UIConsole ui{registry,view};
    ScriptState vm;
    lua_State* L=vm.Get();
    UIState state{ui,registry,L};
    UserUnit unit;
    Spec spec;
    RUnitBlueprint bp{"fixture",&spec};
    Native() {
        Check(!vm.Run(script,"@fixture"));
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        for (bool broken:{true,false}) {
            Check(!vm.Run("result=''","@fixture"));
            Check(!vm.Run(broken ? "broken=true":"broken=false fail=true","@fixture"));
            Receive("",Trial{1}.Message());
            Check(!Detect());
            Check(Result()==(broken ? "" : "[/lua/ui/game/gamemain.lua][/lua/ui/game/gamemain.lua]"));
        }
        Check(!vm.Run("fail=false","@fixture"));
    }
    void Begin(Trial t) { Check(!vm.Run(t.Begin(),"@fixture")); }
    void Receive(const char* name,const std::string& data) {
        state.ReceiveChat(name,{{},data.data(),data.data()+data.size()});
        Check(!lua_gettop(L));
    }
    bool Detect() {
        bool result=state.OnDetectAdjacencyBonus(unit,bp);
        Check(!lua_gettop(L));
        return result;
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};
} // namespace uimessage
int main(int argc,char** argv) { return uimessage::Cases<uimessage::Native>(argc,argv); }