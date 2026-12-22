#include "HudReticle.h"
#include "HudCommandNames.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
std::optional<std::string> HudOrderValue(const LuaObject& order,const char* field) {
    if (!LuaIsTable(order)) return {};
    auto value=LuaRawField(order,field);
    if (!value.Push()) return {};
    auto* L=value.State();
    std::optional<std::string> result;
    if (const char* text=lua_tostring(L,-1)) result=text;
    lua_pop(L,1);
    return result;
}

bool HudReticle(const LuaObject& orders,unsigned caps,const std::string& name) {
    auto priorities=HudCommandNames(caps);
    // The PC lookup ignores __index on both tables and uses only the
    // first command even if its order or reticle field is absent.
    if (priorities.empty() || !LuaIsTable(orders)) return false;
    auto order=LuaRawField(orders,priorities.front().c_str());
    return HudOrderValue(order,"reticle")==name;
}
} // namespace Moho::ui
