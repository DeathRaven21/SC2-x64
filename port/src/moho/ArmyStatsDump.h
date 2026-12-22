#pragma once
#include <functional>
#include <string>

namespace Moho {
class CArmyStats;
using ArmyStatsDirectoryPicker=std::function<std::string()>;
void SIM_SetArmyStatsDirectoryPicker(ArmyStatsDirectoryPicker);
void DumpArmyStats(CArmyStats&);                                               // 0x822d60
} // namespace Moho
