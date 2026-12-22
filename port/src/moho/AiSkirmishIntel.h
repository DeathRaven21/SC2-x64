#pragma once
#include "gpg/Geometry.h"
#include "gpg/RType.h"
#include "gpg/VectorSlot.h"

namespace Moho {
class CAiBrain;

// Value type with its own two reflection slots. The original RTTI lists
// no base classes, and the strategic manager stores these by value.
struct AiSkirmishIntelData {
    virtual gpg::RType* GetClass() const { return gpg::RTYPE_Of<AiSkirmishIntelData>(); } // 0x95e400
    virtual gpg::RRef GetDerivedObjectRef() { return {this,GetClass()}; }         // 0x95e420
    virtual ~AiSkirmishIntelData()=default;
    void Update(CAiBrain&);                                                   // 0x95f2d0
    unsigned mRadar=0,mSonar=0,mLOS=0;                                        // +4..+c
    gpg::Vector3 mPosition{};                                                 // +0x10
};
void SKIRMISH_RegisterIntel();
} // namespace Moho

namespace gpg {
template<> inline constexpr std::size_t VectorSlotBytes<Moho::AiSkirmishIntelData> = 28; // 0x96a750
} // namespace gpg
