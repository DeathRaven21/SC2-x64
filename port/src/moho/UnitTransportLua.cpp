#include "UnitTransportLua.h"
#include "AiTransport.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "Unit.h"

namespace Moho {
namespace {
int DetachAllUnits(lua_State* L) {                                            // 0x6a7120
    auto* unit=Unit::Require(L,1);
    bool destroySome=LuaArgument(L,2).ToBoolean();
    if (unit->mTransport) unit->mTransport->DetachAll(destroySome);
    return 0;
}
constexpr LuaBinding detachAll{"TransportDetachAllUnits","DetachAllUnits(self,destroySomeUnits)",
                               ani_lua::Invoke<DetachAllUnits>};
} // namespace

UnitTransportBindings::UnitTransportBindings(LuaInitGroups& groups)          // 0x6a70c0
    : mDetach(groups.sim,detachAll,"Unit",&UnitMethods()) {
    Unit::RegisterReflection();
}
} // namespace Moho