#include "ArmorDefinition.h"
#include "LuaUtility.h"
#include <cstring>
extern "C" {
#include "lua.h"
}

namespace Moho {
std::list<std::string> ArmorDefinition(lua_State* L,const char* armorName) {
    std::list<std::string> modifiers;
    if (!L || !armorName) return modifiers;
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { lua_settop(L,top); }
    } restore{L,lua_gettop(L)};

    auto module=LuaImport(L,"/lua/common/armordefinition.lua");
    if (!module.Push() || !lua_istable(L,-1)) return modifiers;
    lua_pushliteral(L,"armordefinition");
    lua_rawget(L,-2);
    if (!lua_istable(L,-1)) return modifiers;
    for (unsigned i=1;i<=LuaLength(L,-1);++i) {
        lua_rawgeti(L,-1,int(i));
        if (lua_istable(L,-1)) {
            lua_rawgeti(L,-1,1);
            auto* name=lua_tostring(L,-1);
            const bool found=name && !_stricmp(name,armorName);
            lua_pop(L,1);
            if (found) {
                for (unsigned j=2;j<=LuaLength(L,-1);++j) {
                    lua_rawgeti(L,-1,int(j));
                    if (auto* text=lua_tostring(L,-1)) modifiers.emplace_back(text);
                    lua_pop(L,1);
                }
                break;
            }
        }
        lua_pop(L,1);
    }
    // Return value optimization replaces the list copy at 0x624b60.
    return modifiers;
}
} // namespace Moho
