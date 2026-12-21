#include "../src/moho/ArmorDefinition.h"
#include "../src/moho/ScriptState.h"
#include "armordef_fixture.h"
extern "C" {
#include "lua.h"
}

namespace armor {
struct Native {
    Moho::ScriptState vm;
    void Run(const std::string& source,const char* name) {
        auto* L=vm.Get();
        Check(!vm.Run(source,"@fixture"));
        lua_pushliteral(L,"marker");
        auto result=Moho::ArmorDefinition(L,name);
        Check(lua_gettop(L)==1);
        lua_getglobal(L,"path");
        Emit(lua_tostring(L,-1));
        lua_pop(L,2);
        for (const auto& item:result) Emit(item.c_str());
    }
};
} // namespace armor

int main(int argc,char** argv) {
    return armor::Cases<armor::Native>(argc>1?std::atoi(argv[1]):256);
}
