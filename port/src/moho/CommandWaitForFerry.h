#pragma once
#include "CommandTask.h"
#include "NavigationGoal.h"
#include "ScopedWeakPtr.h"

namespace Moho {
class CUnitWaitForFerryTask final : public CCommandTask {
public:
    CUnitWaitForFerryTask()=default;
    CUnitWaitForFerryTask(CCommandTask&,const NavigationGoal&,Unit*);          // 0x6dee10
    ~CUnitWaitForFerryTask() override;                                        // 0x6dee70
    int Execute() override;                                                    // 0x6def80

    CCommandTask* mParent=nullptr;                                             // +0x30
    ScopedWeakPtr<Unit> mBeacon;                                               // +0x34
    NavigationGoal mGoal{};                                                    // +0x3c
};
} // namespace Moho
