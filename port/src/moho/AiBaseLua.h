#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class AiBaseLuaBindings {
public:
    explicit AiBaseLuaBindings(LuaInitGroups&);
    AiBaseLuaBindings(LuaInitGroups&,Sim*);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
