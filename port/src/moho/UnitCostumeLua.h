#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
struct ResourceFactoryHost;
class UnitCostumeBindings {
public:
    explicit UnitCostumeBindings(LuaInitGroups&,ResourceFactoryHost* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
