#include "EconomyEventLua.h"
#include "AniLuaInternal.h"
#include "EconomyEvent.h"
#include "EconomyEventArchive.h"
#include "Unit.h"

namespace Moho {
LuaMetatableFactory& ScriptEventMethods() {
    static LuaMetatableFactory factory;                                        // 0x8a7bf0
    return factory;
}

namespace {
using ani_lua::Invoke;
int Create(lua_State* L) {                                                     // 0x8a7250
    // The advertised signature omits the optional progress callback.
    lua_settop(L,5);
    auto& unit=*Unit::Require(L,1);
    auto event=std::make_unique<CEconomyEvent>(unit,LuaArgument(L,2).ToNumber(),
        LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber(),LuaObject(L,5));
    auto& owned=AdoptEconomyEvent(unit,std::move(event));
    if (!owned.Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
int Remove(lua_State* L) {                                                     // 0x8a7560
    // The x86 call resolves argument two only. Its unit comes from the event.
    auto* event=RequireScriptObject<CEconomyEvent>(L,2);                       // 0x8a7ad0
    DetachEconomyEvent(*event).reset();
    return 0;
}
int Done(lua_State* L) {                                                       // 0x8a76a0
    lua_pushboolean(L,RequireScriptObject<CEconomyEvent>(L,1)->IsDone());
    return 1;
}
constexpr LuaBinding create{"CreateEconomyEvent",
    "event = CreateEconomyEvent(unit, energy, mass, timeInSeconds)",Invoke<Create>};
constexpr LuaBinding removeEvent{"RemoveEconomyEvent",
    "RemoveEconomyEvent(unit, event)",Invoke<Remove>};
constexpr LuaBinding done{"EconomyEventIsDone","bool = EconomyEventIsDone(event)",Invoke<Done>};
} // namespace

EconomyEventLuaBindings::EconomyEventLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.EconomyEvent",EconomyEventMethods(),"CEconomyEvent"),
      mBase(groups.sim,EconomyEventMethods(),ScriptEventMethods(),"CEconomyEvent",
            "derived from CScriptEvent"),
      mCreate(groups.sim,create),mRemove(groups.sim,removeEvent),mDone(groups.sim,done) {
    ECON_RegisterEventArchive();
}
} // namespace Moho
