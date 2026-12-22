#include "optionslua_fixture.h"
#include "../src/moho/OptionsMenuLua.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace optionslua {
using namespace Moho;
struct Native {
    ScriptState vm;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    LuaInitGroups groups;
    OptionsMenuBindings bindings{groups,menu};
    ui::Scene layout;
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        Check(!vm.Run(script,"@setup"));
        layout.active=false;
        menu.layout=&layout;
        host.displayBindings=Show;
        auto& v=menu.values.emplace_back();
        v.key=name;
        v.type=OptionsMenu::Type::Number;
        for (int n:choices) v.choices.push_back({"","",n,false});
        lua_getglobal(vm.Get(),"update");
        v.update=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
    }
    std::string Eval(int i,const std::string& code) {
        if (i==5) OptionsMenuBindings::Register(vm.Get(),menu);
        layout.visible=false;
        host.bindingsBlocked=i%3==2;
        auto& v=menu.values.front();
        v.changed=false;
        Check(!vm.Run(code,"@test"));
        Check(!lua_gettop(vm.Get()));
        std::printf(" %d%d/%d",int(layout.visible),int(v.changed),v.index);
        lua_getglobal(vm.Get(),"result");
        std::string result=lua_tostring(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return result;
    }
};
} // namespace optionslua
int main(int argc,char** argv) { return optionslua::Run<optionslua::Native>(argc,argv); }
