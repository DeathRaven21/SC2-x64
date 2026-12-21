#pragma once
#include "CommandQueue.h"

namespace Moho {
void ConsumeCompletedOrder(Unit&,CUnitCommand&);
void RecheckBuildQueue(CUnitCommandQueue&);                                    // 0x7fb390
void IncreaseCommandCount(CUnitCommand*,int count);                            // 0x7ff5a0
void DecreaseCommandCount(CUnitCommand*,int count);                            // 0x7ff600
void SetCommandTarget(CUnitCommand&,const SCommandTarget&);                    // 0x7f37d0
} // namespace Moho
