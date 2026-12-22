#include "FrontendBindings.h"
#include "AniLuaInternal.h"
#include "FrontendLifecycle.h"
#include "UIFrontEnd.h"
#include "UIManager.h"

namespace Moho {
namespace {
template<bool active> int Toggle(lua_State* state) {
    static_cast<FrontendBindings*>(LuaBindingContext(state))->Activate(active);
    // The callback reports one result without pushing one. For a call with
    // arguments this returns the last argument. With none it returns the
    // executing closure, which we push explicitly through the Lua API.
    if (!lua_gettop(state)) {
        lua_Debug frame{};
        if (!lua_getstack(state,0,&frame) || !lua_getinfo(state,"f",&frame)) lua_pushnil(state);
    }
    return 1;
}
} // namespace

FrontendBindings::FrontendBindings(LuaInitGroups& groups,UIFrontEnd& menu,FrontendLifecycle& owner)
    : front(menu),lifecycle(owner),
      initialize(groups.user,{"UIFrontEndInit",
          "UIFrontEndInit - Initializes the UIFrontEnd interface handling.",
          ani_lua::Invoke<Toggle<true>>},"<global>",nullptr,this),
      shutdown(groups.user,{"UIFrontEndShutdown",
          "UIFrontEndShutdown - Shuts down the UIFrontEnd interface handling.",
          ani_lua::Invoke<Toggle<false>>},"<global>",nullptr,this) {}

void FrontendBindings::Activate(bool value) {
    auto* manager=CUIManager::Current();
    if (!(useNewFrontend?useNewFrontend():(manager && manager->UseNewFrontend()))) return;
    if (value) lifecycle.Initialize();                                         // 0xc4cc00
    else lifecycle.Shutdown();                                                // 0xc4ccc0
    front.SetActive(value);
}
} // namespace Moho