#pragma once
#include "CommandTask.h"
#include "EntitySet.h"
#include "NavigationGoal.h"

namespace Moho {
class CUnitCarrierLaunch final : public CCommandTask {
public:
    CUnitCarrierLaunch()=default;                                             // 0x6d1bb0
    CUnitCarrierLaunch(CCommandTask&,const NavigationGoal&,const UnitSet&);   // 0x6d1c00
    ~CUnitCarrierLaunch() override;                                           // 0x6d1d30
    int Execute() override;                                                   // 0x6d1da0

    NavigationGoal mGoal;                                                     // +0x30
    bool mSelected=false;                                                      // +0x54
    UnitSet mRemaining;                                                        // +0x58
};
} // namespace Moho
