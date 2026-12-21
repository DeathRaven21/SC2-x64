#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class AiPersonalityLuaBindings {
public:
    explicit AiPersonalityLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mMethods;
};
} // namespace Moho
