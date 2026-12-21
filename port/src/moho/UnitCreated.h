#pragma once

namespace Moho {
class Unit;
struct SUnitCreationData;

// The callbacks and counters follow the initial armor and influence update.
void NotifyUnitCreated(Unit&,const SUnitCreationData&);                        // 0x7971cc..0x797993
} // namespace Moho
