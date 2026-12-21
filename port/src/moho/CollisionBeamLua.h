#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
LuaMetatableFactory& CollisionBeamMethods();                                  // 0x1577d94
class CollisionBeamBindings {
public:
    explicit CollisionBeamBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
