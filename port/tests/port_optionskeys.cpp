#include "optionskeys_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIMap.h"
extern "C" {
#include <lua.h>
}

namespace optionskeys {
using namespace Moho;
struct Native {
    ScriptState vm;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Element groups[count],bindings[count],actions[count],scroll;
    float range[4]{};
    Native() {
        Check(!vm.Run(script,"@setup"));
        host.lua=vm.Get();
        host.scrollRange=[&](ui::Element& e,float a,float b,float c,float d) {
            Check(&e==&scroll);
            range[0]=a;range[1]=b;range[2]=c;range[3]=d;
        };
        menu.scrollbar=&scroll;
        for (int i=0;i<count;++i) menu.keys.push_back({groups+i,bindings+i,actions+i});
    }
    void Start(int i) {
        Check(!vm.Run("build("+std::to_string(i)+")","@case"));
        for (int j=0;j<count;++j) {
            groups[j].visible=(i+j)%5==3;
            bindings[j].style.text=actions[j].style.text="initial";
        }
        menu.keyOffset=i%4;
    }
    void Update(int id,float d) {
        if (id<0) menu.PopulateBindings();
        if (id==0) menu.ScrollLines(d);
        if (id==1) menu.ScrollPages(d);
        if (id==2) menu.ScrollTo(d);
        Check(!lua_gettop(vm.Get()));
    }
    void Dump() {
        Range(menu.keyCount,menu.keyOffset,range);
        for (int j=0;j<count;++j) Entry(groups[j].visible,bindings[j].style.text,actions[j].style.text);
    }
    void Stop() {
        lua_getglobal(vm.Get(),"result");
        std::printf(" %s",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
};
} // namespace optionskeys
int main(int argc,char** argv) {
    int result=optionskeys::Run<optionskeys::Native>(argc,argv);
    try {
        Moho::ui::CheckMapSize<60>(0x4444443);
        optionskeys::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}
