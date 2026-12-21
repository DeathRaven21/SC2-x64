#pragma once
#include "Task.h"

namespace Moho {
class Unit;
class UnitWeapon;

class CFireWeaponTask final : public CTask {                                  // 0x137b064
public:
    CFireWeaponTask();                                                        // 0x7dcba0
    explicit CFireWeaponTask(UnitWeapon&);                                     // 0x7dcc90
    ~CFireWeaponTask() override;                                              // 0x7dcc40
    int Execute() override;                                                   // 0x7dcd10
    static int InstanceCount();                                               // 0x7e71b0
    int TicksRemaining() const { return mTicks; }                              // 0x7dca30
    Unit* mUnit=nullptr;                                                      // +0x1c
    UnitWeapon* mWeapon=nullptr;                                              // +0x20
    int mTicks=0;                                                             // +0x24
};
} // namespace Moho
