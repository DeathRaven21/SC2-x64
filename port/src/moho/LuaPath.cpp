#include "LuaPath.h"
#include "LuaTable.h"
#include "gpg/Decimal.h"
#include <cstdint>
#include <cstring>
#include <string>
extern "C" {
#include <lua.h>
}

namespace Moho {
bool LuaPathNumber(const char* text,float& number) {
    char* tail=nullptr;
    float value=static_cast<float>(gpg::STR_Strtod(text,&tail));
    if (tail==text) return false;
    while (*tail==' ' || (*tail>='\t' && *tail<='\r')) ++tail;
    if (*tail) return false;
    number=value;
    return true;
}

LuaObject LuaRawIndex(const LuaObject& value,int index) {
    auto* L=value.State();
    if (!value.Push()) return {};
    if (lua_istable(L,-1)) lua_rawgeti(L,-1,index);
    else lua_pushnil(L);
    LuaObject result(L,-1);
    lua_pop(L,2);
    return result;
}

LuaObject LuaGetByName(LuaObject object,const char* path) {
    // LuaPlus splits into components before deciding which ones to look
    // up as integer keys. Missing components terminate the search.
    for (;;) {
        if (!LuaIsTable(object)) return LuaNil(object.State());
        auto* dot=std::strchr(path,'.');
        std::string part(path,dot?dot-path:std::strlen(path));
        float number;
        if (LuaPathNumber(part.c_str(),number)) {
            // The x87 conversion produces a signed 64-bit integer. Only
            // the low word reaches Lua. Overflow's indefinite value has
            // a zero low word, as does the floating point infinity case.
            const auto wide=number>=-0x1p63f && number<0x1p63f
                ? static_cast<std::int64_t>(number):INT64_MIN;
            int index=static_cast<std::int32_t>(static_cast<std::uint32_t>(wide));
            object=LuaRawIndex(object,index);
        } else object=LuaRawField(object,part.c_str());
        if (!dot || LuaIsNil(object)) return object;
        path=dot+1;
    }
}
} // namespace Moho
