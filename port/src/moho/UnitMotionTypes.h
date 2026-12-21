#pragma once
#include "UnitMotion.h"

namespace Moho {
// Both event words are stored as full signed ints even though the carrier
// approach code only examines a few values.
enum EUnitMotionCarrierEvent : int {};
enum EAirCombatState : int {};

void UNITMOTION_RegisterEnums();
} // namespace Moho
