#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class PlatoonSquadLuaBindings {
public:
    explicit PlatoonSquadLuaBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
