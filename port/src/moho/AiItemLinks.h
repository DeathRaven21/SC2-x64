#pragma once
#include "AiSkirmishItem.h"
#include "gpg/RPointerType.h"

namespace Moho {
void STRATEGY_RegisterItemLinks();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiSkirmishItem>
    =".PAVAiSkirmishItem@Moho@@";
} // namespace gpg
