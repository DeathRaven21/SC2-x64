#pragma once
#include "gpg/Geometry.h"

namespace Moho {
class CPlatoon;
class SimArmy;
class Unit;

int ArmyPoolTransportSlots(SimArmy&,int experimentals);                       // 0x9077d0
bool PlatoonCanUseTransports(CPlatoon&);                                      // 0x907dd0
unsigned TeleporterReadyTick(const Unit&);
Unit* FindPlatoonTeleporter(CPlatoon&,gpg::Vector3 goal);                     // 0x907ff0
} // namespace Moho
