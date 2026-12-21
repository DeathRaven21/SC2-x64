#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"

namespace Moho {
class CUnitRefuel final : public CCommandTask {
public:
    CUnitRefuel()=default;                                                     // 0x6f44d0
    CUnitRefuel(CCommandTask&,Unit&);                                          // 0x6f44f0
    ~CUnitRefuel() override;                                                   // 0x6f4600
    int Execute() override;                                                   // 0x6f4a30

    ScopedWeakPtr<Unit> mPlatform;                                             // +0x30
    bool mReserved=false,mCarrier=false;                                       // +0x38, +0x39
private:
    int Approach(Unit&,bool passThrough);
    int Depart(Unit&);
};
CUnitRefuel* CreateRefuel(CCommandTask&,Unit*);                                // 0x6f56f0
void COMMAND_RegisterRefuelTask();
} // namespace Moho
