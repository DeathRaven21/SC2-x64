#pragma once

namespace Moho {
class Unit;
class Sim;
class SimArmy;

// Creates a replacement owned by the destination army. The old entity is
// retired by the simulation after the transfer and its callbacks finish.
Unit* ChangeUnitArmy(Sim&,Unit*,SimArmy&);                                    // 0x8795f0
} // namespace Moho
