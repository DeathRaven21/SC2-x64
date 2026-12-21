#pragma once
#include "LuaFactory.h"

namespace Moho {
class REntityBlueprint;

LuaMetatableFactory& UnitMethods();                                           // 0x1577d24
LuaMetatableFactory& ProjectileMethods();                                     // 0x1577d9c
LuaMetatableFactory& PropMethods();                                           // 0x1577da4
LuaObject EntityPrototype(lua_State*,const REntityBlueprint&);                // 0x75cdb0
} // namespace Moho
