#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class AiSkirmishBase;
void STRATEGY_RegisterBases();
} // namespace Moho
namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiSkirmishBase> = ".PAVAiSkirmishBase@Moho@@";
} // namespace gpg
