#pragma once
#include "AiSkirmishEvent.h"
#include "gpg/RMapType.h"
#include "gpg/RPointerType.h"

namespace Moho {
using SkirmishEventLinks=std::map<int,std::vector<AiSkirmishEvent*>>;
void STRATEGY_RegisterEventLinks();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiSkirmishEvent>
    =".PAUAiSkirmishEvent@Moho@@";
template<> inline constexpr const char* PointerDescriptor<Moho::AiSkirmishResponse>
    =".PAUAiSkirmishResponse@Moho@@";
template<> void RMapType<int,std::vector<Moho::AiSkirmishEvent*>>::Load(ReadArchive*,void*,int,RRef*);
template<> void RMapType<int,std::vector<Moho::AiSkirmishEvent*>>::Save(WriteArchive*,void*,int,RRef*);
} // namespace gpg
