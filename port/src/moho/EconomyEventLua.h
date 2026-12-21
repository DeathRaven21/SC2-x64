#pragma once
#include "LuaBinder.h"

namespace Moho {
LuaMetatableFactory& EconomyEventMethods();                                   // 0x1577ddc
LuaMetatableFactory& ScriptEventMethods();                                    // 0x1577de4

class EconomyEventLuaBindings {
public:
    explicit EconomyEventLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate,mRemove,mDone;
};
} // namespace Moho
