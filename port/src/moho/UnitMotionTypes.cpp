#include "UnitMotionTypes.h"
#include "SerializedEnum.h"

namespace Moho {
// These six enum descriptors all finish with empty token lists. In
// particular, names used by movement callbacks are not archive tokens.
void UNITMOTION_RegisterEnums() {
    detail::RegisterSerializedEnum<MotionState>(                                      // 0x7b1940
        "EUnitMotionState",".?AW4EUnitMotionState@Moho@@");
    detail::RegisterSerializedEnum<EUnitMotionCarrierEvent>(                                      // 0x7b1a60
        "EUnitMotionCarrierEvent",".?AW4EUnitMotionCarrierEvent@Moho@@");
    detail::RegisterSerializedEnum<HorizontalMotion>(                                      // 0x7b1b80
        "EUnitMotionHorzEvent",".?AW4EUnitMotionHorzEvent@Moho@@");
    detail::RegisterSerializedEnum<VerticalMotion>(                                      // 0x7b1ca0
        "EUnitMotionVertEvent",".?AW4EUnitMotionVertEvent@Moho@@");
    detail::RegisterSerializedEnum<TurnMotion>(                                      // 0x7b1dc0
        "EUnitMotionTurnEvent",".?AW4EUnitMotionTurnEvent@Moho@@");
    detail::RegisterSerializedEnum<EAirCombatState>(                                      // 0x7b1ee0
        "EAirCombatState",".?AW4EAirCombatState@Moho@@");
}
} // namespace Moho
