#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "EntitySet.h"

namespace Moho {
class CommandTaskFactory;
class RUnitBlueprint;

class CUnitGuardTask final : public CCommandTask,public Listener<ECommandEvent> {
public:
    CUnitGuardTask()=default;                                                 // 0x6e0dc0
    CUnitGuardTask(CCommandTask&,const SCommandTarget&);                       // 0x6e0ea0
    ~CUnitGuardTask() override;                                               // 0x6e1500
    void RefreshTarget();                                                     // 0x6e1720
    Unit* FactoryLeader(Unit*,UnitSet&) const;                                // 0x6e19a0
    gpg::Vector3 EngineerGoal();                                               // 0x6e1a70
    gpg::Vector3 RebuildGoal();                                                // 0x6e1c90
    gpg::Vector3 Goal();                                                       // 0x6e1f90
    bool Outside(float);                                                      // 0x6e2190
    bool DoneHelping() const;                                                 // 0x6e2350
    CommandTaskFactory& Factory() const;
    void FactoryWork();                                                       // 0x6e2530
    Entity* AttackTarget();                                                   // 0x6e2810
    const RUnitBlueprint* RebuildTarget(SOCellPos&);                          // 0x6e2990
    Entity* ReclaimTarget();                                                  // 0x6e2a90
    bool MatchesGuardPosition(Unit&) const;                                   // 0x6e2bc0
    Unit* SupportTarget();                                                    // 0x6e2d10
    void StartSupport(Unit&);                                                 // 0x6e3990
    void ReleasePoint();
    void FollowMovement();                                                    // 0x6e3b60
    void BeginWork();                                                         // 0x6e4290
    int Execute() override;                                                    // 0x6e42c0
    void OnEvent(ECommandEvent) override;                                     // 0x6e48b0

    CCommandTask* mParent=nullptr;                                            // +0x3c
    ScopedWeakPtr<CUnitCommand> mWork,mCommand;                               // +0x40, +0x48
    SCommandTarget mTarget;                                                    // +0x50
    bool mFollow=false,mFactory=false;                                         // +0x70, +0x71
    bool mEngineerFactory=false,mEngineerTeam=false;                          // +0x72, +0x73
    bool mFerryFactory=false,mFerryTarget=false,mWaitForBuild=false;           // +0x74..76
    ScopedWeakPtr<Unit> mGuarded;                                              // +0x78
    gpg::Vector3 mPosition{};                                               // +0x80
    SOCellPos mLastCell{-1,-1};                                              // +0x8c
    gpg::Vector3 mReserved{};                                               // +0x90
};

void COMMAND_RegisterGuardTasks();
} // namespace Moho
