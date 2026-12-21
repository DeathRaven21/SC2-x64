#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
LuaMetatableFactory& UnitWeaponMethods();                                      // 0x1577dbc

class UnitWeapon;
// The unit and weapon methods both read a priority array from slot two.
void ReadWeaponPriorities(lua_State*,UnitWeapon&);

class Sim;
// The optional borrowed Sim belongs to the registered VM and outlives the
// bound functions. A single-simulation VM may use the weapon owner instead.
class UnitWeaponLuaBindings {
public:
    explicit UnitWeaponLuaBindings(LuaInitGroups&,Sim* simulation=nullptr);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho