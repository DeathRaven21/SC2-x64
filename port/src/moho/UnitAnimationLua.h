#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
enum EAnimPackType { EAPT_Base,EAPT_Override };

class UnitManipulatorBindings {
public:
    explicit UnitManipulatorBindings(LuaInitGroups&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};

class UnitAnimationLuaBindings {
public:
    explicit UnitAnimationLuaBindings(LuaInitGroups&,Sim* simulation=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
