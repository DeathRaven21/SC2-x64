#pragma once
#include "PlatoonOrders.h"
#include "PlatoonTask.h"
#include "SimulationEnums.h"

namespace Moho {
EPathMoveType PlatoonPathMove(const CPlatoon&);                                // 0x842f50
gpg::Vector3 PlatoonPosition(const CPlatoon&);                                // 0x843000
void StopPlatoon(CPlatoon&,ESquadClass);                                      // 0x843b40
CUnitCommandList LoadPlatoon(CPlatoon&,Unit*,ESquadClass);                   // 0x847d70

class PlatoonUseTeleportTask final : public PlatoonTask {
public:
    PlatoonUseTeleportTask()=default;
    PlatoonUseTeleportTask(PlatoonTask&,gpg::Vector3,ESquadClass);            // 0x904a40
    ~PlatoonUseTeleportTask() override;                                        // 0x904ad0
    int Execute() override;                                                   // 0x904ef0

    gpg::Vector3 mGoal{};                                                     // +0x40
    ScopedWeakPtr<Unit> mGate;                                                // +0x4c
    ESquadClass mSquad=SQUADCLASS_Unassigned;                                 // +0x54
    bool mSaved12F=false,mApproaching=false,mLoading=false;                   // +0x58..5a
};

class PlatoonTeleporterResetTask final : public PlatoonTask {
public:
    PlatoonTeleporterResetTask()=default;
    explicit PlatoonTeleporterResetTask(PlatoonTask&);                         // 0x9053d0
    int Execute() override;                                                   // 0x905580
    ScopedWeakPtr<Unit> mGate;                                                // +0x40
};
} // namespace Moho
