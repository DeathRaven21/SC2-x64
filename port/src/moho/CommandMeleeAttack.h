#pragma once
#include "AiAttacker.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "SimulationCoords.h"

namespace Moho {
class CUnitMeleeAttackTargetTask final : public CCommandTask, public Listener<EAiAttackerEvent>,
                                         public Listener<ECommandEvent> {
public:
    CUnitMeleeAttackTargetTask();                                             // 0x6e7810
    CUnitMeleeAttackTargetTask(CCommandTask&,const SCommandTarget&,bool);      // 0x6e7930
    ~CUnitMeleeAttackTargetTask() override;                                    // 0x6e9860
    void ResumeGoal();                                                        // 0x6e7a10
    void SetGoal(SOCellPos);                                                  // 0x6e7a70
    void MoveTo(gpg::Vector3);                                                // 0x6e7ae0
    void Track(Entity&);                                                      // 0x6e7bd0
    void RememberTarget();                                                    // 0x6e7c90
    bool WithinScanRadius() const;                                            // 0x6e7cf0
    void Approach();                                                          // 0x6e7da0
    void FollowTarget();                                                      // 0x6e7e90
    void AbortMove();                                                         // 0x6e7ed0
    bool AssignTarget(const SCommandTarget&);                                  // 0x6e7f00
    bool TouchesTarget() const;                                               // 0x6e7f40
    Unit* PickTarget(bool& foundCell);                                         // 0x6e82a0
    void Begin();                                                             // 0x6e8c60
    int Execute() override;                                                   // 0x6e8df0
    void OnEvent(EAiAttackerEvent) override;                                   // 0x6e9550
    void OnEvent(ECommandEvent) override;                                      // 0x6e97f0

    CCommandTask* mParent=nullptr;                                             // +0x48
    CUnitCommand* mCommand=nullptr;                                            // +0x4c
    SCommandTarget mTarget;                                                    // +0x50
    gpg::Vector3 mPosition{};                                                  // +0x70
    SOCellPos mCell{-32768,-32768};                                           // +0x7c
    bool mMobile=false,mFormation=false,mFirst=true,mReserved=false;            // +0x80..83
private:
    enum State { Start,WaitForGroup,FindTarget,Follow,Approaching,Closing,Fighting,Withdraw,Finish };
    void ResumeThread();
    void ClearIfUnpacking();
    void Release();
    void Reserve(gpg::Vector3);
    void ReserveCell();
    int SelectOpponent();
    void MatchFocus();
    gpg::Vector3 CellCenter() const;
};

bool InSameFootprintCell(const Unit&,const gpg::Vector3&);                       // 0x7037d0
} // namespace Moho
