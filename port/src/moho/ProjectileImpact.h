#pragma once
#include "SimulationEnums.h"
#include "gpg/Geometry.h"

namespace Moho {
class Entity;
class Sim;
struct SCommandTarget;
EImpactType ClassifyImpact(const Sim&,gpg::Vector3,Entity*);                  // 0x761fe0
const char* ImpactName(int type);                                             // 0x7620d0
bool DirectHit(const SCommandTarget&,int type,Entity*);                       // 0x700e80
} // namespace Moho
