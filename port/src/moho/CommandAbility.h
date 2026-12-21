#pragma once
#include "AbilityEffects.h"
#include "AbilityModifiers.h"
#include "AbilityWeapons.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "UnitEnums.h"

namespace Moho {
struct UnitAbilityInfo;

class CUnitAbilityTask final : public CCommandTask {                          // 0x1368b44
public:
    CUnitAbilityTask() { mTarget.mType=STITARGET_Entity; }                                               // 0x6b0270
    CUnitAbilityTask(CCommandTask*,Unit&,Sim&,CUnitCommand&);                  // 0x6b0370
    ~CUnitAbilityTask() override;                                              // 0x6b0590
    int Execute() override;                                                   // 0x6b0840

    RAbilityBlueprint* mBlueprint=nullptr;                                     // +0x30
    CUnitCommand* mCommand=nullptr;                                            // +0x34, borrowed
    SCommandTarget mTarget;                                                    // +0x38
    AbilityEffects mEffects;                                                   // +0x58
    ERuleBPUnitCommandCaps mSavedCaps{};                                       // +0x68
    std::vector<AbilityEnableState> mAbilities;                                // +0x6c
    std::vector<AbilityTaskWeaponState> mWeapons;                              // +0x7c
    std::string mPrimaryLabel;                                                 // +0x8c
    std::uint8_t mPushClass=0;                                                // +0xa8
private:
    UnitAbilityInfo* Find() const;
    int Begin();
    int Activate();                                                            // 0x6b0f10
    int Deactivate();                                                          // 0x6b1280
    int Finish();                                                              // 0x6b1570
    void Undo();                                                               // 0x6b15a0
};
} // namespace Moho
