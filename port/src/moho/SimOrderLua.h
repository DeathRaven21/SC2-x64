#pragma once
#include "LuaBinder.h"
#include <memory>
#include <vector>

namespace Moho {
class CUnitCommand;
class Sim;

void InsertCoordinatedCommand(std::vector<CUnitCommand*>&,std::size_t index,
                              CUnitCommand*);                                // 0x8056f0/0x805c60
class SimOrderLuaBindings {
public:
    explicit SimOrderLuaBindings(LuaInitGroups&,Sim* simulation=nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
