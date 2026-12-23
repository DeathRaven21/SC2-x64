#pragma once
#include "LuaCallObserver.h"
#include "LuaObject.h"
#include "LuaUtility.h"

namespace Moho {
// Both managers ask the same user script before testing for an overwrite.
// The empty string means the proposed filename passed validation.
inline std::string FilenameValidationMessage(lua_State* L,const std::string& name) {
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{L,lua_gettop(L)};
    constexpr auto method="GetFilenameValidationMessage";
    auto validate=LuaImportedField(L,"/lua/ui/file_validation.lua",method);
    if (!validate.Push()) throw LuaRuntimeError(method);
    lua_pushstring(L,name.c_str());
    if (LuaCallback(L,1,1,method)) {
        const char* problem=lua_tostring(L,-1);
        throw LuaRuntimeError(problem?problem:method);
    }
    std::size_t size=0;
    const char* message=lua_tolstring(L,-1,&size);
    return message?std::string(message,size):std::string{};
}
} // namespace Moho
