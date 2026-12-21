#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class AiBaseLuaBindings {
public:
    explicit AiBaseLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
