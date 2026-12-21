#pragma once
#include "CommandTask.h"
#include "CommandUnits.h"
#include "NavigationGoal.h"

namespace Moho {
class CUnitAssistMoveTask final : public CCommandTask {
public:
    CUnitAssistMoveTask()=default;                                            // 0x6baa50
    CUnitAssistMoveTask(CCommandTask&,const NavigationGoal&);                  // 0x6ba930
    ~CUnitAssistMoveTask() override;                                          // 0x6baaa0
    int Execute() override;                                                   // 0x6bb680
    bool ShouldTransport(Unit&) const;                                        // 0x6babe0
    CommandUnits SelectPassengers();                                          // 0x6badc0
    void PickUp();                                                            // 0x6bb240
    void Unload();                                                            // 0x6bb330
    void FinishMove();                                                        // 0x6bb640

    CCommandTask* mParent=nullptr;                                             // +0x30
    NavigationGoal mGoal{};                                                   // +0x34
    gpg::Vector3 mCenter{};                                                   // +0x58
    bool mPathPending=false;                                                 // +0x64
};
} // namespace Moho
