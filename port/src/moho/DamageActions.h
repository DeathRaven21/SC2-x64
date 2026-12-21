#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

// Standalone hosts supply a borrowed simulation. In a running game the
// Lua registry supplies it at call time, including calls from coroutines.
class DamageActionBindings {
public:
    explicit DamageActionBindings(LuaInitGroups&,Sim* simulation=nullptr);
    DamageActionBindings(LuaInitGroups& groups,Sim& sim) : DamageActionBindings(groups,&sim) {}
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho