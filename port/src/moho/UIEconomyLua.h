#pragma once
#include "LuaBinder.h"

namespace Moho {
struct SimConsoleContext;

class UIEconomyLua {
public:
    explicit UIEconomyLua(const SimConsoleContext& view) : mView(view) {}
    int GetEconomyTotals(lua_State*) const;                                    // 0xa3e6f0
    int GetResourceSharing(lua_State*) const;                                  // 0xa3efb0
    static const LuaBinding bindings[3];
    void Register(lua_State*);
private:
    const SimConsoleContext& mView;
};

struct UIEconomyBindings {
    UIEconomyBindings(LuaInitGroups&,UIEconomyLua&);
private:
    CScrLuaBinder mTotals,mSharing,mTicks;
};
} // namespace Moho
