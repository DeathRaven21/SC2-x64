#pragma once
#include "AiAttacker.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include <limits>

namespace Moho {
class IAiNavigator;

class CUnitAttackTargetTask final : public CCommandTask, public Listener<EAiAttackerEvent>,
                                    public Listener<ECommandEvent> {
public:
    CUnitAttackTargetTask();                                                   // 0x6bc3d0
    CUnitAttackTargetTask(CCommandTask&,const SCommandTarget&,bool,UnitWeapon*); // 0x6bc4f0
    ~CUnitAttackTargetTask() override;                                         // 0x6bdfe0
    void Begin();                                                             // 0x6bc5b0
    float AttackRange() const;                                                // 0x6bc750
    void SetGoal(const gpg::Vector3&);                                        // 0x6bc800 / 0x6bc880
    void Track(Entity*);                                                      // 0x6bc8a0
    bool RememberTarget();                                                    // 0x6bc8c0
    bool Within(float) const;                                                 // 0x6bc920
    bool Approach();                                                          // 0x6bc9c0
    void FollowTarget();                                                      // 0x6bcc60
    void AbortMove();                                                         // 0x6bcca0
    bool AssignTarget(const SCommandTarget&);                                  // 0x6bccc0
    int Execute() override;                                                   // 0x6bcd40
    void OnEvent(EAiAttackerEvent) override;                                   // 0x6bdd60
    void OnEvent(ECommandEvent) override;                                      // 0x6bde70

    CCommandTask* mParent=nullptr;                                             // +0x48
    CUnitCommand* mCommand=nullptr;                                            // +0x4c
    UnitWeapon* mWeapon=nullptr;                                               // +0x50
    SCommandTarget mTarget;                                                    // +0x54
    static constexpr float invalid=std::numeric_limits<float>::quiet_NaN();
    gpg::Vector3 mPosition{invalid,invalid,invalid};                             // +0x74
    bool mMobile=false,mFormation=false,mFirst=true;                           // +0x80..+0x82
private:
    enum State { Start,WaitForGroup,Choose,BackAway,Approaching,Firing,Finish };
    void Wake();
    void ClearIfUnpacking();
    bool AllowedToPursue() const;
    int Retreat(IAiAttacker&);
    int UpdateApproach(IAiAttacker*,IAiNavigator*,UnitWeapon*);
    int UpdateFiring(IAiAttacker*);
};

bool HasMeleeWeapon(const Unit&);                                               // 0x7a1e80
bool AttackPositionBlocked(const Unit&,const gpg::Vector3&);                     // 0x701060
} // namespace Moho
