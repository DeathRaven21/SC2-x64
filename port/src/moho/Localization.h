#pragma once
#include "LuaBindings.h"
#include <string>

namespace Moho {

extern const LuaBinding LocalizationBindings[2];
void LOC_RegisterLua(lua_State*);
std::string LOC(lua_State*,const char* text);                                 // 0x4a1800

// Scene labels can be bound before the translation table is installed.
// Resolve the authored caption before prepending a hotkey or a count.
inline std::string LOC_Fallback(std::string text) {
    if (text.compare(0,5,"<LOC ")==0) {
        auto end=text.find('>');
        if (end!=std::string::npos) text.erase(0,end+1);
    }
    return text;
}

} // namespace Moho
