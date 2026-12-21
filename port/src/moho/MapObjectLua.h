#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;

class MapObjectLuaBindings {
public:
    explicit MapObjectLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
