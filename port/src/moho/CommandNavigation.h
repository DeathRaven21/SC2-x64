#pragma once
#include "AiSkirmishBase.h"

namespace Moho {
class CCommandTask;
class CUnitCommand;
class Unit;
enum EUnitCommandType : int;

void NotifyCommandIdle(Unit&);                                                 // 0x79a620
void UpdateCommandSpeed(Unit&);                                                // 0x7a0c90
bool HasCommandCapability(unsigned caps,EUnitCommandType);                     // 0x7fcf20
bool CanNavigateToCommand(const Unit&,const CUnitCommand&);                   // 0x6d3e60
CCommandTask* StopCommand(CCommandTask&);                                     // 0x6d5e10
} // namespace Moho
