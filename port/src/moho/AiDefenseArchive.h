#pragma once
#include "AiSkirmishEvent.h"
#include "gpg/RPointerType.h"

namespace Moho {
void STRATEGY_RegisterDefenses();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiSkirmishDefensivePoint>
    =".PAUAiSkirmishDefensivePoint@Moho@@";
} // namespace gpg
