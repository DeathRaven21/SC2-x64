#include "hudreticle_fixture.h"
#include "HudReticle.h"
#include "LuaObject.h"
#include "ScriptState.h"
extern "C" {
#include <lua.h>
}

int main(int argc,char** argv) {
    Moho::ScriptState vm;
    if (vm.Run(hudreticle::source,"@hudreticle")) return 2;
    auto* L=vm.Get();
    lua_getglobal(L,"orders");
    Moho::LuaObject orders(L,-1);
    lua_pop(L,1);
    return hudreticle::Run(argc,argv,[&](unsigned mask,const char* name) {
        auto result=Moho::ui::HudReticle(orders,mask,name);
        if (lua_gettop(L)) std::abort();
        return result;
    });
}
