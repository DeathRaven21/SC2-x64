#pragma once
#include "LuaBinder.h"

namespace Moho {
struct SimConsoleContext;

void RegisterBuildTemplateLua(lua_State*,SimConsoleContext&);
struct BuildTemplateBindings {
    BuildTemplateBindings(LuaInitGroups&,SimConsoleContext&);
private:
    CScrLuaBinder mGenerate,mGet,mSet,mClear;
};
} // namespace Moho
