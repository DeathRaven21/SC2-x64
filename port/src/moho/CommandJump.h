#pragma once
#include "AbilityEnableState.h"
#include "AiNavigatorEnums.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "ScopedWeakPtr.h"
#include "UnitEnums.h"
#include <vector>

namespace Moho {
class CUnitJumpTask final : public CCommandTask,public Listener<EAiNavigatorEvent> {
public:
    CUnitJumpTask()=default;                                                  // 0x6e53d0
    CUnitJumpTask(CCommandTask&,CUnitCommand&,gpg::Vector3);                   // 0x6e5470
    ~CUnitJumpTask() override;                                                 // 0x6e5550
    int Execute() override;                                                   // 0x6e5a40
    void OnEvent(EAiNavigatorEvent) override;                                 // 0x6e6570

    CCommandTask* mParent=nullptr;                                            // +0x3c
    gpg::Vector3 mDestination{};                                              // +0x40
    ScopedWeakPtr<CUnitCommand> mCommand;                                      // +0x4c
    float mDistance=0;                                                        // +0x54
    int mStillTicks=0;                                                        // +0x58
    gpg::Vector3 mPreviousPosition{};                                         // +0x5c
    ERuleBPUnitCommandCaps mSavedCaps{};                                       // +0x68
    ERuleBPUnitMovementType mMovement=ERuleBPUnitMovementType(11);             // +0x6c
    std::vector<AbilityEnableState> mAbilities;                                // +0x70
    bool mAirborne=false,mRestore=false;                                       // +0x80,+0x81
private:
    float GroundHeight() const;
    float Speed() const;
    void Descend(float remaining,bool cancel);
    void Restore();
    bool Start();
};

void COMMAND_RegisterJumpTask();
} // namespace Moho
