#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "NavigationGoal.h"

namespace Moho {
class CUnitEscortTask final : public CCommandTask,public Listener<ECommandEvent> {
public:
    CUnitEscortTask()=default;                                                // 0x6daf80
    CUnitEscortTask(CCommandTask&,const SCommandTarget&);                      // 0x6db070
    ~CUnitEscortTask() override;                                              // 0x6db340
    void RefreshTarget();                                                    // 0x6db510
    gpg::Vector3 ReservePoint();                                              // 0x6db5d0
    gpg::Vector3 Goal() const;                                               // 0x6db720
    bool Outside(float) const;                                               // 0x6db830
    bool InArea(const NavigationGoal&) const;                                 // 0x6db930
    bool DoneHelping() const;                                                // 0x6db9f0
    Entity* AttackTarget();                                                  // 0x6dba50
    bool MatchesEscortPosition(const Unit&) const;                            // 0x6dbb70
    void Attack(Entity&);                                                    // 0x6dbcc0
    void FollowMovement();                                                   // 0x6dbd40
    void BeginWork();                                                        // 0x6dc080
    int Execute() override;                                                  // 0x6dc0b0
    void OnEvent(ECommandEvent) override;                                     // 0x6dc490

    CCommandTask* mParent=nullptr;                                           // +0x3c
    ScopedWeakPtr<CUnitCommand> mWork,mCommand;                              // +0x40, +0x48
    SCommandTarget mTarget;                                                   // +0x50
    bool mFollow=false,mWaitForBuild=false;                                  // +0x70..71
    ScopedWeakPtr<Unit> mEscorted;                                            // +0x74
    gpg::Vector3 mPosition{},mReserved{};                                    // +0x7c, +0x88
    NavigationGoal mLastGoal{};                                              // +0x94
};
} // namespace Moho
