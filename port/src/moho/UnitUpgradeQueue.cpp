#include "Sim.h"
#include "EntityFrameVector.h"

namespace Moho {
// NotifyUpgrade inlines this append at 0x7cfbc5. Army visibility is tested
// by the caller. The queue retains both original IDs, including repeats.
void Sim::QueueUnitUpgrade(EntId from,EntId to) {                             // 0x7d9f80
    AppendFrameRecord(mUnitUpgrades,{from,to});                              // 0x7d9f20
}
} // namespace Moho
