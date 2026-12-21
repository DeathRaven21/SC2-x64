#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"

namespace Moho {
class CUnitTeleportTask final : public CCommandTask {
public:
    CUnitTeleportTask()=default;
    CUnitTeleportTask(CCommandTask&,const SCommandTarget&,Unit&,const VTransform&,bool); // 0x6f9620
    ~CUnitTeleportTask() override;                                            // 0x6f9c30
    int Execute() override;                                                   // 0x6f9760

    SCommandTarget mTarget;                                                   // +0x30
    ScopedWeakPtr<Unit> mTeleporter;                                          // +0x50
    CUnitCommand* mCommand=nullptr;                                           // +0x58
    draw::Rotation mRotation{};                                               // +0x5c
    SOCellPos mCell{-1,-1};                                                   // +0x6c
    bool mCheckRange=false,mSelf=false;                                       // +0x70, +0x71
    int mElapsed=0,mDuration=0;                                               // +0x74, +0x78
};

CUnitTeleportTask* CreateTeleportTask(CCommandTask&,const SCommandTarget&,Unit&,
                                      const VTransform&,bool);                // 0x6f9ff0
int TeleportDuration(const Unit&);
bool TeleportCoolingDown(const Unit&,unsigned now,int& delay);
} // namespace Moho
