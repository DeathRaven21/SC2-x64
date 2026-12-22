#include "viewfocus_fixture.h"
#include "../src/moho/CameraDragger.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/WorldViewFocus.h"
#include "../src/moho/WorldViewSettings.h"
extern "C" {
#include <lua.h>
}

namespace mauitest {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    WorldViewFocus view;
    WorldPointer pointer;
    bool visible=false,dirty=false,controller=false;
    void Run(const char* code) { Check(!vm.Run(code,"@focus")); }
    Native() {
        Run(focusScript);
        pointer.visible=[this](bool v) { if (visible!=v) dirty=true;visible=v; };
        pointer.move=[](WorldPointer::Point p) { PointerMoved(p.x,p.y); };
    }
    void Begin(const FocusPlan& p) {
        Run(p.init.c_str());
        view.active=p.active;
        pointer.active=p.captured;
        WorldViewSettings::disableCursorFixing=p.disabled;
        controller=p.controller;
        pointer.saved={int(p.i*37)-140,int(p.i*3)+6};
        visible=p.i&16;dirty=false;
        ui::hudCommands.common=p.mask;
        for (U i=0;i<8;++i) ui::hudCommands.buttons[i]=p.slot==i?p.name:"another";
    }
    int Allow(bool request) { return view.AllowEndMode(L,request,controller); }
    void Lose() { view.Lose(L,pointer); }
    void Gain() { view.Gain(L,controller); }
    void Clear() { view.Clear(); }
    void Replace(const FocusPlan& p) {
        Run(p.replace.c_str());
        lua_gc(L,LUA_GCCOLLECT,0);
    }
    void Show() {
        FocusState(view.active,pointer.active,visible,dirty,LuaIsTable(view.saved.data),
                   view.saved.name.c_str());
    }
    void Finish() {
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Clear();
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return mauitest::FocusCases<mauitest::Native>(argc,argv);
}
