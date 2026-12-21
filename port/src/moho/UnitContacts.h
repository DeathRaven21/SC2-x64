#pragma once
#include "NavigationIndex.h"

namespace Moho {
class Prop;
class Unit;

// Separate from the moving agents and the per-unit obstruction index.
// Props own their entries and can be removed by their script callbacks.
class UnitContactIndex {
public:
    bool Attach(Prop&);                                                       // 0x83c350
    bool Detach(Prop&);                                                       // 0x83c390
    void Notify(Unit&);                                                       // 0x83c550
private:
    NavigationIndex mIndex;
};
void NotifyUnitContacts(Unit&);
} // namespace Moho
