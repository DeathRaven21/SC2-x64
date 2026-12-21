#pragma once
#include "BuildTaskHelper.h"
#include "CUnitCommand.h"
#include "CommandTask.h"

namespace Moho {
bool FaceBuildPosition(Unit&,const gpg::Vector3&);

class CUnitRepairTask final : public CCommandTask,public Listener<ECommandEvent> { // 0x13691b0
public:
    CUnitRepairTask()=default;                                                // 0x6c3650
    CUnitRepairTask(CCommandTask&,Unit&);                                     // 0x6c36c0
    CUnitRepairTask(CCommandTask&,Unit*);                                     // pod assistance may supply null
    ~CUnitRepairTask() override;                                              // 0x6c3810
    bool FullyRestored() const;                                               // 0x6c3c20
    int Execute() override;                                                   // 0x6c3d50
    void OnEvent(ECommandEvent) override;                                     // 0x6c4920

    CRepairTaskHelper mRepair;                                                // +0x3c
    CUnitCommand* mCommand=nullptr;                                           // +0x54
    ScopedWeakPtr<Unit> mTarget,mActive,mFocus;                              // +0x58,+0x60,+0x68
    unsigned mGuardCount=0;                                                   // +0x70
    bool mStationary=false,mAssisting=false;                                  // +0x74,+0x75
};
} // namespace Moho
