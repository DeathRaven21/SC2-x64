#pragma once
#include "Economy.h"
#include "SimulationEnums.h"
#include "STIUnitCollections.h"
#include "STIUnitConstant.h"
#include "STIUnitIds.h"
#include <array>
#include <memory>
#include <string>

namespace Moho {
class CAniPose;

// 0x68ce80. Field suffixes refer to the original 0x450-byte record. The
// local ID lists and two of the flags are copied but never visit the archive.
struct SSTIUnitVariableData {
    SSTIUnitVariableData()=default;
    SSTIUnitVariableData(const SSTIUnitVariableData&);                          // 0x61f290
    SSTIUnitVariableData& operator=(const SSTIUnitVariableData&);                // 0x67bb20
    ~SSTIUnitVariableData()=default;                                            // 0x620d30

    EntId mUnknown00{0xf0000000u};
    std::array<int,5> mUnknown04{};
    unsigned mUnknown18=0;
    int mUnknown1C=0;
    long long mUnknown20=0;
    EJobType mJob=JOB_None;
    std::array<float,4> mUnknown2C{{-1,0,0,0}};
    std::array<std::array<int,3>,3> mUnknown3C{};
    ERuleBPUnitMovementType mMovement=RULEUMT_None;
    EPathMoveType mPathMove=PMT_Invalid;
    std::array<bool,11> mFlags68{{false,false,false,false,true,false,false,true,false,true,true}};
    EntId mUnknown74{0xf0000000u};
    std::array<std::string,2> mUnknown78;
    std::array<SEconValue,3> mEconomy{};
    std::array<EntId,3> mUnknownD4{{{0xf0000000u},{0xf0000000u},{0xf0000000u}}};
    std::array<std::shared_ptr<CAniPose>,2> mPoses;
    std::array<STIUnitIds,3> mLocalIds;
    STIUnitWeapons mWeapons;
    STIUnitAbilities mAbilities;
    STIUnitUpgrades mUpgrades;
    UnitAttributes mAttributes;
};

void STI_RegisterUnitVariable();
} // namespace Moho
