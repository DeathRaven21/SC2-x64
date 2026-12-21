#pragma once
#include "EntityCategory.h"
#include "UnitEnums.h"
#include <array>
#include <limits>
#include <memory>

namespace Moho {
class RUnitBlueprint;
class StatItem;
template<class T> class Stats;

// 0x68cd60, x86 size 0xb8. Keep the float block in memory order until its
// individual consumers identify the fields. The archive order differs.
struct UnitAttributes {
    RUnitBlueprint* mBlueprint=nullptr;
    EntityCategory mCategory;
    std::array<float,29> mValues{{
        1,std::numeric_limits<float>::infinity(),1,1,1,1,1,1,1,                 // +0x30..50
        0,0,0,0,0,                                                             // +0x54..64
        1,1,1,10,5,0,10,                                                      // +0x68..80
        1,1,1,0,1,1,0,0                                                        // +0x84..a0
    }};
    int mUnknownA4=0;
    ERuleBPUnitCommandCaps mCommandCaps{};
    ERuleBPUnitToggleCaps mToggleCaps{};
    EFireState mFireState{};
    bool mUnknownB4=true,mUnknownB5=true,mUnknownB6=true;

    UnitAttributes()=default;
    UnitAttributes(const UnitAttributes&);
    UnitAttributes& operator=(const UnitAttributes&);                           // 0x67be20
};

// 0x617f10, x86 size 0x20. More than one record can own the same tree.
struct SSTIUnitConstantData {
    bool mUnknown00=false;
    std::shared_ptr<Stats<StatItem>> mStats;
    bool mUnknown0C=false;
    std::array<float,3> mValues{};
    bool mUnknown1C=false;
};

void STI_RegisterUnitConstants();
} // namespace Moho
