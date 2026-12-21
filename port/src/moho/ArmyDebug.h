#pragma once
#include "AiMarker.h"

namespace Moho {
class SimArmy;
class CAiBrain;

void DrawPlayableArea(Sim&,const SimArmy&);                                   // 0x80e720
void DrawAttackVectors(const CAiBrain&);                                      // 0x62dec0
void DrawPathGraph(const CAiBrain&);                                          // 0x630040
} // namespace Moho
