#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "gpg/RPointerType.h"
#include <map>

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CCommandTask> = ".PAVCCommandTask@Moho@@";
template<> inline constexpr const char* PointerDescriptor<Moho::CUnitCommand> = ".PAVCUnitCommand@Moho@@";
} // namespace gpg

namespace Moho {
using DispatchMap=std::map<CCommandTask*,CUnitCommand*>;

// The reflected map format has a count. Immediate dispatch instead saves
// owned task pointers and terminates with a null task, without a count.
void DISPATCH_RegisterMap();
void SaveDispatchTasks(gpg::WriteArchive&,const DispatchMap&);                 // 0x653260
void LoadDispatchTasks(gpg::ReadArchive&,DispatchMap&);                        // 0x653310

} // namespace Moho
