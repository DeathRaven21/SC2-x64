#pragma once
#include "EntityCategory.h"
#include "LuaBinder.h"
#include <array>
#include <optional>

namespace Moho {

// The Lua copy owns the set words and borrows the same rules catalog.
LuaObject MakeLuaCategory(lua_State*,const EntityCategory&);                  // 0x5cfae0
// The source userdata or its table's _c_object field must stay alive and
// unchanged while the borrowed reference is in use.
const EntityCategory& AsEntityCategory(const LuaObject&);                    // 0x6080c0

class CategoryLuaBindings {
public:
    explicit CategoryLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,5> entries;
private:
    CScrLuaClassBinder mClass;
    std::array<std::optional<CScrLuaBinder>,5> mFunctions;
};

} // namespace Moho
