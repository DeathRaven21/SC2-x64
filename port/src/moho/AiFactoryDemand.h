#pragma once
#include "Economy.h"
#include <vector>

namespace Moho {
class RBlueprint;
class RUnitBlueprint;
class SimArmy;

std::vector<RBlueprint*> AiFactoryOptions(SimArmy&,const RUnitBlueprint&);    // 0x90b7b0
SEconValue AiFactoryDemand(SimArmy&,const RUnitBlueprint&,float massScale,
                           float energyScale,float rate);                     // 0x90b430
} // namespace Moho
