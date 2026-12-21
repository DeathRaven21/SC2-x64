#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class UnitLinksBindings {
public:
    explicit UnitLinksBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
