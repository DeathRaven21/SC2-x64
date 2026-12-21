#pragma once
#include "CommandTargetReflect.h"
#include "LuaBinder.h"

namespace Moho {
int SCR_PushAiTarget(lua_State*,const CAiTarget&);                            // 0x6a15f0
CAiTarget SCR_ReadAiTarget(lua_State*,int index);                             // 0x6a1730

class AiTargetLuaBindings {
public:
    explicit AiTargetLuaBindings(LuaInitGroups&);
private:
    CScrLuaBinder mTarget;
};
} // namespace Moho
