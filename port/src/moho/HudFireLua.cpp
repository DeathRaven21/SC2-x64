#include "HudFireLua.h"
#include <utility>

namespace Moho::ui {
namespace {
int Cycle(lua_State* L) {                                                      // 0xbcf160
    auto* handler=static_cast<HudFireBinding*>(LuaBindingContext(L));
    if (handler && handler->cycle) handler->cycle();
    return 0;
}
constexpr LuaBinding action{
    "UISetNextSelectionFireMode",
    "SetNextSelectionFireMode - Called on key bound request to cycle through fire mode on selected units.",
    Cycle
};
} // namespace

HudFireBinding::HudFireBinding(LuaInitGroups& groups,std::function<void()> fn)  // 0xbcf170
    : cycle(std::move(fn)),binder(groups.user,action,"<global>",nullptr,this) {}
} // namespace Moho::ui
