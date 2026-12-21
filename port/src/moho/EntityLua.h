#pragma once
#include "LuaBinder.h"

namespace Moho {
class Entity;
Entity* OptionalEntity(lua_State*,int index);                                 // 0x6a1f60
LuaMetatableFactory& EntityMethods();                                         // 0x1577d0c

class EntityLuaBindings {
public:
    explicit EntityLuaBindings(LuaInitGroups& groups)
        : mEntity(groups.sim,"moho.entity_methods",EntityMethods(),"Entity") {} // 0x10783e0
private:
    CScrLuaClassBinder mEntity;
};
} // namespace Moho
