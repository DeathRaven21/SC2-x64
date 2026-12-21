#pragma once
#include "LuaBinder.h"

namespace Moho {
LuaMetatableFactory& FallMethods();                                            // 0x1577dac
LuaMetatableFactory& SinkMethods();                                            // 0x1577db4

class MotorLuaBindings {
public:
    explicit MotorLuaBindings(LuaInitGroups&);
private:
    CScrLuaBinder mFall;
    CScrLuaClassBinder mClass;
    CScrLuaBinder mWhack,mSink;
};
} // namespace Moho
