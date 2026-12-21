#pragma once
#include "AbilityInfo.h"

namespace Moho {
class LuaObject;

struct ArmyAbilityInfo : STIAbilityInfo {
    ArmyAbilityInfo()=default;
    ArmyAbilityInfo(RAbilityBlueprint&,const std::string&,const LuaObject&);   // 0x81cf30
    void Activate(int tick) override;                                          // 0x5ff0b0
    bool CanActivate(int tick) const override;                                 // 0x5ff0e0

    int mRemainingUses=-1,mMaxUses=-1;
};
void ARMY_RegisterAbilityInfo();
} // namespace Moho
