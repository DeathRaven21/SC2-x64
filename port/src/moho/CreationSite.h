#pragma once
#include "SimulationCoords.h"

namespace Moho {
class Sim;
class SimArmy;
class CommandLine;
class RUnitBlueprint;
class Unit;

void EvacuateCreationSite(const Sim&,const SimArmy*,const gpg::Rect2i&);       // 0x7047e0
bool IsCreationSiteClear(const Sim&,Unit* except,const gpg::Rect2i&);          // 0x7044a0
bool FindCreationSite(const Sim&,const RUnitBlueprint&,const SFootprint&,
                      SCoordsVec2&,int step,bool fullMap,bool checkUnits,
                      bool padSkirt,const CommandLine* args=nullptr);           // 0x701930
bool FindCreationSite(const Sim&,const RUnitBlueprint&,SCoordsVec2&,int step,
                      bool fullMap,bool checkUnits,bool padSkirt,
                      const CommandLine* args=nullptr);                        // 0x701f10
} // namespace Moho
