#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Unit;
void SetUnitStun(Unit&,int ticks);

class StunAreaBinding final : public CScrLuaBinder {
public:
    explicit StunAreaBinding(LuaInitGroups&);
};

class UnitActivityBindings {
public:
    explicit UnitActivityBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
