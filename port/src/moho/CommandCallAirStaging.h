#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"

namespace Moho {
class CUnitCallAirStagingPlatform final : public CCommandTask {
public:
    CUnitCallAirStagingPlatform()=default;                                     // 0x6cc2f0
    CUnitCallAirStagingPlatform(CCommandTask&,Unit&);                          // 0x6cc310
    ~CUnitCallAirStagingPlatform() override;                                   // 0x6cc380
    int Execute() override;                                                   // 0x6cc7f0

    ScopedWeakPtr<Unit> mPlatform;                                             // +0x30
    bool mBoarded=false;                                                      // +0x38
};
CUnitCallAirStagingPlatform* CreateCallAirStaging(CCommandTask&,Unit*);        // 0x6cc710
} // namespace Moho
