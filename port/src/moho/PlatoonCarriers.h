#pragma once
#include "EntitySet.h"
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class CPlatoon;
class SimArmy;
class Unit;

struct CarrierDistance {
    gpg::Vector3 point;
    bool operator()(const Unit*,const Unit*) const;                           // 0x907580
};
void SortCarriers(std::vector<Unit*>&,int budget,gpg::Vector3);               // 0x908320
bool SelectCarriers(SimArmy&,UnitSet&,int slots,int experimentals,gpg::Vector3); // 0x906e10
bool SelectCarriers(CPlatoon&,UnitSet&);                                      // 0x907610
bool HasCarrierCapacity(const CPlatoon&);                                     // 0x907c70
} // namespace Moho
