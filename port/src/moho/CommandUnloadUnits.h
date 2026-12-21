#pragma once
#include "CommandTask.h"
#include "EntitySet.h"
#include "NavigationGoal.h"

namespace Moho {
class CUnitUnloadUnits final : public CCommandTask {
public:
    CUnitUnloadUnits()=default;                                                // 0x6fc470
    CUnitUnloadUnits(CCommandTask&,const NavigationGoal&,const UnitSet&,CUnitCommand*); // 0x6fc4f0
    ~CUnitUnloadUnits() override;                                              // 0x6fc6c0
    void SelectPassengers();                                                  // 0x6fc5b0
    int Execute() override;                                                    // 0x6fca90

    NavigationGoal mGoal;                                                     // +0x30
    bool mRestricted=false;                                                   // +0x54
    UnitSet mRequested,mSelected;                                             // +0x58,+0x80
    ScopedWeakPtr<CUnitCommand> mCommand;                                     // +0xa8
};
} // namespace Moho
