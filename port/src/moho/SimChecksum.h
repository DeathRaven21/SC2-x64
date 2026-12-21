#pragma once
namespace Moho {
class Sim;
unsigned SIM_ChecksumPeriod(Sim&);
void SIM_PublishChecksum(Sim&);
void SIM_UpdateChecksum(Sim&);                                                 // 0x87de60
} // namespace Moho
