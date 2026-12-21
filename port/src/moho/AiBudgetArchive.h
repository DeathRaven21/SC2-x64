#pragma once
#include "AiSkirmishResourceManager.h"
#include "gpg/RMapType.h"
#include "gpg/RPointerType.h"

namespace Moho {
using AiResourceValues=std::map<ESkirmishResourceType,float>;
using AiResourceLinks=std::map<EEconResource,AiResourceTypeManager*>;
void STRATEGY_RegisterBudgets();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::AiResourceTypeManager>
    =".PAUAiResourceTypeManager@Moho@@";
template<> void RMapType<Moho::ESkirmishResourceType,float>::Load(ReadArchive*,void*,int,RRef*);
template<> void RMapType<Moho::ESkirmishResourceType,float>::Save(WriteArchive*,void*,int,RRef*);
template<> void RMapType<Moho::EEconResource,Moho::AiResourceTypeManager*>::Load(ReadArchive*,void*,int,RRef*);
template<> void RMapType<Moho::EEconResource,Moho::AiResourceTypeManager*>::Save(WriteArchive*,void*,int,RRef*);
} // namespace gpg
