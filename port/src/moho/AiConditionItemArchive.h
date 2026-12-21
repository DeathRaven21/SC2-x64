#pragma once
#include "AiSkirmishConditions.h"
#include "gpg/RPointerType.h"

namespace Moho {
using AiConditionItem=AiSkirmishConditionStatus;
void CONDITION_RegisterItems();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiConditionItem>
    =".PAVAiConditionItem@Moho@@";
} // namespace gpg
