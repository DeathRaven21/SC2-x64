#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
// These class and base descriptors populate the numeric entries that the
// game's Class() inspects when it constructs an entity's Lua prototype.
class EntitySubclassBindings {
public:
    explicit EntitySubclassBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mProjectile,mUnit;
    CScrLuaBaseClassSpec mProjectileBase,mUnitBase,mPropBase;
    CScrLuaClassBinder mProp;
};

class EntitySensorBindings {
public:
    explicit EntitySensorBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
