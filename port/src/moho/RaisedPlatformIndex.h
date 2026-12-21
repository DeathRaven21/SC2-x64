#pragma once
#include "NavigationIndex.h"

namespace Moho {
class Unit;

// The +0x38 index in the occupancy owner stores the raised decks of
// units. It is independent of the prop index at +0x280b8.
class RaisedPlatformIndex {
public:
    static bool RefreshBounds(Unit&);                                         // 0x7a0060
    bool Attach(Unit&);                                                       // 0x83c250
    bool Detach(Unit&);                                                       // 0x83c300
    void Refresh(Unit&);                                                      // 0x83c450
private:
    NavigationIndex mIndex;
};
void RefreshUnitPlatform(Unit&);
} // namespace Moho
