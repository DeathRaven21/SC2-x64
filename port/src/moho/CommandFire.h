#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"

namespace Moho {
class UnitWeapon;

class CUnitFireAtTask final : public CCommandTask {
public:
    CUnitFireAtTask()=default;
    CUnitFireAtTask(CCommandTask& parent,const SCommandTarget&);               // 0x6d6490
    ~CUnitFireAtTask() override;                                               // 0x6d69d0
    int Execute() override;                                                    // 0x6d65b0

    CCommandTask* mParent=nullptr;                                             // +0x30
    SCommandTarget mTarget;                                                    // +0x34
    UnitWeapon* mWeapon=nullptr;                                               // +0x54
    ESiloType mSilo{};                                                         // +0x58
};
CUnitFireAtTask* CreateFireAtTask(CCommandTask&,const SCommandTarget&);       // 0x6d63c0
} // namespace Moho
