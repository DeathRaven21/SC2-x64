#include "OptionsMenuLua.h"
#include "AniLuaInternal.h"
#include "OptionsMenu.h"

namespace Moho {
namespace {
OptionsMenu& Menu(lua_State* L) {
    return *static_cast<OptionsMenu*>(LuaBindingContext(L));
}
int SetValue(lua_State* L) {                                                  // 0xc65f60, 0xc65fd0
    bool silent=LuaArgument(L,3).ToBoolean();
    int value=LuaArgument(L,2).ToInteger();
    auto* key=LuaArgument(L,1).ToString();
    if (key) Menu(L).SelectNumber(key,value,silent);
    return 1; // both globals return the top argument without pushing
}
int ShowBindings(lua_State* L) {                                              // 0xc660b0
    Menu(L).ShowBindings();
    return 1;
}
constexpr LuaBinding bindings[]{
    {"UIOptionsSetValue","UIOptionsSetValue - Sets a value for a given option key.",ani_lua::Invoke<SetValue>},
    {"UIShowKeyBindings","UIShowKeyBindings - Shows the current key bindings.",ani_lua::Invoke<ShowBindings>}
};
} // namespace

OptionsMenuBindings::OptionsMenuBindings(LuaInitGroups& groups,OptionsMenu& menu)
    : setValue(groups.user,bindings[0],"<global>",nullptr,&menu),               // 0xc65f70
      showBindings(groups.user,bindings[1],"<global>",nullptr,&menu) {}         // 0xc660c0
void OptionsMenuBindings::Register(lua_State* L,OptionsMenu& menu) {
    RegisterLuaBindings(L,bindings,2,&menu);
}
} // namespace Moho
