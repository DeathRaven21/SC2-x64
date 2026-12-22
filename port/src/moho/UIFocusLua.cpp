#include "UIFocusLua.h"
#include "UserWorldInput.h"
#include "LuaVectors.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UserOrderContext& Orders(lua_State* L) { return *static_cast<UserOrderContext*>(LuaBindingContext(L)); }

int MousePosition(lua_State* L) {                                              // 0xa42060
    auto& view=Orders(L).view;
    SCR_VectorObject(L,draw::Point2{view.pointerX,view.pointerY}).PushArgument(L);
    return 1;
}
int SetFocus(lua_State* L) {                                                   // 0xa42170
    auto* world=Orders(L).view.world;
    unsigned index=unsigned(LuaArgument(L,1).ToInteger());
    if (index!=~0u) --index;
    if (world) world->RequestFocusArmy(int(index));
    return 0;
}
int GetFocus(lua_State* L) {                                                   // 0xa421d0
    auto army=Orders(L).view.army;
    lua_pushnumber(L,army==~0u?-1.f:float(int(army+1)));
    return 1;
}
int Observer(lua_State* L) {                                                   // 0xa422b0
    auto& orders=Orders(L);
    unsigned army=orders.view.army;
    lua_pushboolean(L,army>=orders.armies.size() || !orders.armies[army]);
    return 1;
}

const LuaBinding bindings[]={
    {"GetMouseScreenPos","vector GetMouseScreenPos()",MousePosition},
    {"SetFocusArmy","SetFocusArmy(armyIndex or -1)",SetFocus},
    {"GetFocusArmy","GetFocusArmy()",GetFocus},
    {"IsObserver","IsObserver()",Observer}
};
} // namespace

UIFocusBindings::UIFocusBindings(LuaInitGroups& groups,UserOrderContext& orders)
    : mPointer(groups.user,bindings[0],"<global>",nullptr,&orders),
      mSet(groups.user,bindings[1],"<global>",nullptr,&orders),
      mGet(groups.user,bindings[2],"<global>",nullptr,&orders),
      mObserver(groups.user,bindings[3],"<global>",nullptr,&orders) {}

void RegisterUIFocusLua(lua_State* L,UserOrderContext& orders) {
    RegisterLuaBindings(L,bindings,4,&orders);
}
} // namespace Moho
