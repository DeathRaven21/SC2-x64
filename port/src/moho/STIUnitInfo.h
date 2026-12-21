#pragma once
#include "AbilityInfo.h"
#include "EntityCategory.h"
#include <string>

namespace Moho {
class CCommandTask;

// 0x61bcc0, 0x61c160, 0x61bd70. Unknown fields are named by original
// offset. 0x79f88f indexes layer restrictions by the layer bit position.
struct UnitWeaponInfo {
    EntityCategory mUnknown00,mUnknown28;
    ELayer mLayer=LAYER_None;
    EntityCategory mTargetRestrictByLayer[5];
    float mUnknown120=0,mUnknown124=10000,mUnknown128=0;
    bool mUnknown12C=false;

    UnitWeaponInfo()=default;
    UnitWeaponInfo(const UnitWeaponInfo&);
    UnitWeaponInfo& operator=(const UnitWeaponInfo&);
};

struct UnitAbilityInfo : STIAbilityInfo {                                      // 0x6172c0
    CCommandTask* mCommandTask=nullptr;
};

struct UnitUpgrade {
    bool mUnknown00=true;                                                      // 0x616470
    std::string mName;
};

void STI_RegisterUnitInfo();
} // namespace Moho
