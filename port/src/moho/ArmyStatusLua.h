#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
void SubmitVictoryArmyStats(Sim&);                                           // 0x87e800

class ArmyStatusLuaBindings {
public:
    explicit ArmyStatusLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
