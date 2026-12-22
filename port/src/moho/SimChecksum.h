#pragma once
#include "ArmyCommand.h"
namespace Moho {
class Sim;
unsigned SIM_ChecksumPeriod(Sim&);
void SIM_PublishChecksum(Sim&);
bool SIM_ReadChecksum(const Sim&,unsigned beat,SimChecksum&);                 // 0x87b750
void SIM_UpdateChecksum(Sim&);                                                 // 0x87de60
} // namespace Moho
