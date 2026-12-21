#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"

namespace Moho {
class CUnitCallTeleport final : public CCommandTask {
public:
    CUnitCallTeleport()=default;
    CUnitCallTeleport(CCommandTask&,Unit&);                                    // 0x6cb670
    ~CUnitCallTeleport() override;                                             // 0x6cb750
    int Execute() override;                                                   // 0x6cbbf0

    ScopedWeakPtr<Unit> mCarrier;                                              // +0x30
    bool mReleased=false,mReserved=false;                                      // +0x38, +0x39
    int mElapsed=0,mDuration=0;                                               // +0x3c, +0x40
};
CUnitCallTeleport* CreateCallTeleport(CCommandTask&,Unit*);                    // 0x6cbb10
} // namespace Moho
