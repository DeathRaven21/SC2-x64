#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

// SimBoot provides the game through the Lua registry. Standalone script
// hosts can supply a borrowed Sim when installing the bindings instead.
class UnitTransferBindings {
public:
    explicit UnitTransferBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
