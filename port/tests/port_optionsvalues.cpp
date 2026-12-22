#include "optionsvalues_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/UserPrefs.h"
extern "C" {
#include <lua.h>
}

namespace optionsvalues {
using namespace Moho;
struct Native {
    ScriptState vm;
    CUserPrefs prefs;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Scene scenes[pageCount];
    ui::Element controls[pageCount][items];
    Native() {
        Check(!vm.Run(script,"@init"));
        host.lua=vm.Get();
        host.preferences=&prefs;
        menu.menu=&scenes[0];
        menu.audioVideo=&scenes[1];
        menu.controls=&scenes[2];
        menu.interfacePage=&scenes[3];
        menu.advanced=&scenes[4];
        for (int i=0;i<pageCount;++i) for (int j=0;j<items;++j) {
            auto& e=controls[i][j];
            e.name=names[j];
            e.kind=j==3 || j==4?ui::Kind::Bar:j==5?ui::Kind::Image:ui::Kind::Label;
            scenes[i].AddLayer(e);
        }
    }
    int Id(const ui::Element* e) {
        for (int i=0;i<pageCount;++i) for (int j=0;j<items;++j)
            if (e==&controls[i][j]) return i*items+j;
        Check(!e);
        return -1;
    }
    void Load(int i) {
        for (auto& row:controls) for (auto& e:row) e.userData=-1;
        host.controller=(i&1)!=0;
        Check(!vm.Run(Script(i),"@case"));
        lua_getglobal(vm.Get(),"profile");
        prefs.WriteObject("profile",LuaObject(vm.Get(),-1));
        lua_pop(vm.Get(),1);
        menu.LoadValues();
        Check(!lua_gettop(vm.Get()) && !lua_gettop(prefs.State()));
        Check(prefs.ReadInt("profile.current",-1)==1+i%3);
    }
    void Dump() {
        for (auto& v:menu.values) {
            Value(v.key.c_str(),v.group.c_str(),int(v.type),v.defaultIndex,v.defaultNumber,v.index,v.number,
                  v.minimum,v.maximum,v.increment,Id(v.bar),Id(v.label),v.set.Type(),v.ignore.Type(),
                  v.update.Type(),v.tooltip.c_str(),v.changed,v.pending,v.restart);
            for (auto& c:v.choices) Choice(c.text.c_str(),c.key.c_str(),c.number,c.flag);
        }
        for (auto& row:controls) for (auto& e:row) std::printf(" %d",e.userData);
        lua_getglobal(vm.Get(),"result");
        std::printf(" %s",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
};
} // namespace optionsvalues
int main(int argc,char** argv) { return optionsvalues::Run<optionsvalues::Native>(argc,argv); }
