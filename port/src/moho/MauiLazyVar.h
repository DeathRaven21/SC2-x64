#pragma once
#include "LuaObject.h"

namespace Moho {
// A layout variable is the same callable table visible to the UI script.
// Leave the Lua module in charge of invalidation and dependency tracking.
class MauiLazyVar {
public:
    MauiLazyVar()=default;
    explicit MauiLazyVar(lua_State*);                                         // 0x980160
    float Get() const;                                                       // 0x980340
    void Set(float) const;                                                   // 0x9804e0
    const LuaObject& Object() const { return mValue; }
private:
    LuaObject mValue;
};
} // namespace Moho
