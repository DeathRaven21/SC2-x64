#pragma once
#include "CommandTask.h"
#include "SimulationCoords.h"

namespace Moho {
class NavigationGroup;

// 0x1369b60. A single group elects to recheck on the first task
// evaluated each tick. Its other tasks consume that cached answer.
class CUnitGroupSyncTask final : public CCommandTask {
public:
    CUnitGroupSyncTask()=default;                                              // 0x6e00a0
    CUnitGroupSyncTask(CCommandTask*,Unit&,Sim&,const gpg::Vector3&);          // 0x6e00d0
    ~CUnitGroupSyncTask() override;                                            // 0x6e02b0
    bool Ready() const;                                                        // 0x6e0120
    int Execute() override;                                                    // 0x6e0220

    SOCellPos mCell{};                                                         // +0x30
};

CUnitGroupSyncTask* CreateGroupSyncTask(CCommandTask*,Unit&,Sim&,const gpg::Vector3&); // 0x6e0530
void COMMAND_RegisterGroupSyncTask();
} // namespace Moho
