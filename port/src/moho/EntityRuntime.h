#pragma once
#include "SimulationEnums.h"

namespace Moho {
class Entity;
void ChangeEntityLayer(Entity&,ELayer);                                        // 0x761d30

// The simulation owns queued entities. This only schedules destruction.
void MarkDestroyed(Entity&);                                                  // 0x7600a0
} // namespace Moho
