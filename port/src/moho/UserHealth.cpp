#include "UserHealth.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UserUnit.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

void UserUnitDamaged(UserUnit& unit,lua_State* L,Broadcaster<UserUnit*>* listeners) {
    if (listeners) listeners->Notify(&unit);                                   // 0xabda80
    if (!L) return;
    const int base=lua_gettop(L);
    auto module=LuaImport(L,"/lua/ui/game/gamemain.lua");
    if (module.Push()) {
        auto callback=LuaRawField(LuaObject(L,-1),"OnFocusArmyUnitDamaged");
        if (callback.Push() && unit.Table().PushArgument(L).State())
            lua_pcall(L,1,0,0);                                               // 0x639b70
    }
    // An error in the UI script ends this notification only (0xab7ea3).
    lua_settop(L,base);
}

void UserUnitHealed(UserUnit& unit,Broadcaster<UserUnit*>* listeners) {
    if (listeners) listeners->Notify(&unit);
}

} // namespace Moho
