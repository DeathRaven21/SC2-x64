#pragma once
#include "SimulationCoords.h"
#include "STIStates.h"
#include "gpg/RFastVectorType.h"

namespace gpg {
// Both reflection resize and deserialization fill new slots with invalid
// values. The defaults of standalone values are independent of this policy.
template<> struct RFastVectorDefault<Moho::EntId> {                           // 0x603710, 0x603b50
    static Moho::EntId Get() { return {0xf0000000u}; }
};
template<> struct RFastVectorDefault<Moho::SOCellPos> {                       // 0x6038f0, 0x603cd0
    static Moho::SOCellPos Get() { return {INT16_MIN,INT16_MIN}; }
};
} // namespace gpg

namespace Moho {
void STI_RegisterCommandVectors();
} // namespace Moho
