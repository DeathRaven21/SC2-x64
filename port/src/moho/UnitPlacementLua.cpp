#include "UnitPlacementLua.h"
#include "AniLuaInternal.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"

namespace Moho {
UnitPlacementLua::UnitPlacementLua(LuaInitGroups& groups,UserOrderContext& orders,const STIMap& map)
    : mOrders(orders),mMap(map),
      mCreate(groups.user,{"CreateUnitAtMouse","CreateUnitAtMouse",ani_lua::Invoke<Create>},
              "<global>",nullptr,this) {}                                      // 0x9ccea0

int UnitPlacementLua::Create(lua_State* L) {                                  // 0x9ccef0
    auto& self=*static_cast<UnitPlacementLua*>(LuaBindingContext(L));
    auto& orders=self.mOrders;
    if (!orders.view.session || !orders.rules) return 0;
    const char* name=LuaArgument(L,1).ToString();
    if (!name) return 0;
    auto* bp=orders.rules->FindUnit(RResId(name));
    if (!bp) return 0;
    const unsigned army=unsigned(LuaArgument(L,2).ToInteger());
    const auto& cursor=orders.view.cursor;
    SCoordsVec2 position{cursor.x+LuaArgument(L,3).ToNumber(),
                         cursor.z+LuaArgument(L,4).ToNumber()};
    const float angle=LuaArgument(L,5).ToNumber();
    if (!bp->Query10()) {
        const auto p=bp->mFootprint.Snap(self.mMap,position);
        position={p.x,p.z};
    }
    orders.driver.CreateUnit(army,RResId(bp->mBlueprintId.c_str()),position,angle);
    return 0;
}
} // namespace Moho
