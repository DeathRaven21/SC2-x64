#pragma once
#include "SimulationEnums.h"
#include "SimulationTime.h"
#include <string>

namespace Moho {
class RAbilityBlueprint;

// The blueprint is borrowed. A default record has no blueprint until load.
struct STIAbilityInfo {
    STIAbilityInfo()=default;                                                   // 0x5400b0
    STIAbilityInfo(RAbilityBlueprint&,const std::string& name);                // 0x540060
    static constexpr float SecondsPerTick=Moho::SecondsPerTick;               // 0x541830

    virtual void SetEnabled(bool value) { mEnabled=value; }                     // 0x541840
    virtual void SetState(EAbilityStateType state) { mState=state; }            // 0x541880
    virtual void Activate(int tick);                                           // 0x541850
    virtual void ResetTimers();                                                // 0x541860
    virtual void SetActivationTick(int tick) { mActivationTick=tick; }         // 0x541870
    virtual void StartCooldown(int tick);                                      // 0x541890
    virtual bool CanActivate(int tick) const;                                  // 0x5400e0
    virtual ~STIAbilityInfo()=default;

    RAbilityBlueprint* mBlueprint=nullptr;
    int mActivationTick=-1,mCooldownTick=-1;
    EAbilityStateType mState=EAST_Ready;
    bool mEnabled=false,mActivated=false;
    std::string mName;
};

void ABILITYINFO_RegisterReflection();

} // namespace Moho
