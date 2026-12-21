#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

// Registers the Projectile metatable used by EntityPrototype. The closures
// can borrow a simulation or retrieve the active game from the VM.
class ProjectileLuaBindings {
public:
    explicit ProjectileLuaBindings(LuaInitGroups&,Sim* =nullptr);
    ProjectileLuaBindings(LuaInitGroups& groups,Sim& sim) : ProjectileLuaBindings(groups,&sim) {}
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho