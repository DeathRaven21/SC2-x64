#include "worldview_native.h"
#include "../src/moho/UserOrderLua.h"
#include "usercap_fixture.h"

int main(int argc,char** argv) {
    using namespace Moho;
    bindtest::Entities host;
    worldselect::Data grid;
    worldselect::Native client(grid,nullptr);
    LuaInitGroups groups;
    UserOrderLuaBindings bindings(groups,client.orders);
    ScriptState ui;
    auto* L=ui.Get();
    groups.user.Apply(L);
    usercap::Test(argc>1?std::atoi(argv[1]):64,[&](const std::string& expr) {
        if (ui.Run(expr.c_str(),"@command-caps")) std::abort();
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    });
    if (lua_gettop(L)) std::abort();
}
