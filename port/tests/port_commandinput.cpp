#include "../src/moho/HudCommandInput.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/HudUnitCommand.h"
#include "commandinput_fixture.h"
extern "C" {
#include <lua.h>
}

namespace commandinput {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::HudCommandHost host;
    ui::HudCommandScene layout{host};
    ui::HudCommandInput input{layout,
        [](U cap,const std::string& id) { Trial::Report('P',cap,id.c_str()); },
        [](U cap,const std::string& id) { Trial::Report('A',cap,id.c_str()); }};
    Native() {
        Check(!vm.Run(script,"@commandinput"));
        lua_getglobal(vm.Get(),"orders");
        layout.orders=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
    }
    std::string Test(Trial t) {
        for (int k=0;k<8;++k) {
            layout.directions[k].command=t.Cap(k);
            layout.directions[k].ability=t.Id(k);
        }
        ui::HudUnitCommand unit;
        Check(unit.command==0x80000000u);
        unit.ability.mName=t.UnitOrder();
        RResId copy=unit.GetAbility();
        unit.ability.mName="changed";
        Check(copy.mName==t.UnitOrder());
        Trial::Report('U',unit.command,copy.mName.c_str());
        MauiEvent e{};
        e.type=EMauiEventType(t.Type());
        e.button=EMauiJoystickButton(t.Button());
        Check(input.Button(e) && input.Analog(e));
        auto result=input.Icon(layout.orders,t.Command());
        Check(!lua_gettop(vm.Get()));
        return result;
    }
};
} // namespace commandinput
int main(int argc,char** argv) {
    return commandinput::Run<commandinput::Native>(argc,argv);
}
