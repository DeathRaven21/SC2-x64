#include "Localization.h"
#include "LuaObject.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
int GetXboxLanguageId(lua_State* state) {                                      // 0x4a19d0, 0x4a1a40
    lua_pushliteral(state,"us");
    return 1;
}

int GetXboxLocaleRatingsId(lua_State* state) {                                 // 0x4a1ad0, 0x4a1b40
    lua_pushliteral(state,"");
    return 1;
}

// 0x4a1be0. The LuaPlus call takes a rooted copy of the callable.
// Copy its result into owned storage before restoring the stack.
std::string Translate(const LuaObject& callable,const char* text) {
    auto* state=callable.State();
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{state,lua_gettop(state)};
    callable.Push();
    lua_pushstring(state,text);
    if (lua_pcall(state,1,1,0)!=0) {
        auto* message=lua_tostring(state,-1);
        throw LuaRuntimeError(message ? message : "");
    }
    auto* result=LuaArgument(state,-1).ToString();
    if (!result) throw LuaRuntimeError("LOC returned a non-string value");
    return result;
}
} // namespace

const LuaBinding LocalizationBindings[2]={
    {"GetXboxLanguageId","GetXboxLanguageId - Gets our language ID from the Xbox.",
     GetXboxLanguageId},
    {"GetXboxLocaleRatingsId","GetXboxLocaleRatingsId - Gets locale ratings string ID from the Xbox.",
     GetXboxLocaleRatingsId}
};

void LOC_RegisterLua(lua_State* state) {                                        // 0x4a19e0, 0x4a1ae0
    RegisterLuaBindings(state,LocalizationBindings,2,nullptr);
}

std::string LOC(lua_State* state,const char* text) {
    if (!state || !text) return text ? text : "";
    lua_pushliteral(state,"LOC");
    lua_rawget(state,LUA_GLOBALSINDEX); // LuaPlus 0xed2bc0 uses raw lookup.
    if (lua_isnil(state,-1)) {
        lua_pop(state,1);
        return text;
    }
    LuaObject callable(state,-1);
    lua_pop(state,1);
    return Translate(callable,text);
}

} // namespace Moho
