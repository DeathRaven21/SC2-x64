#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"

namespace Moho {
struct CommandUnits;
class CUnitCommand;
class RVendorBlueprint;

struct UnitVendor {
    Unit* mUnit;
    const RVendorBlueprint* mBlueprint;

    bool Use(CommandUnits&);                                                   // 0x7da780
    bool AutoVend(CommandUnits&);                                              // 0x7da7f0
};

class CUnitResurrectTask final : public CCommandTask {
public:
    CUnitResurrectTask()=default;
    CUnitResurrectTask(CCommandTask&,Unit*);                                    // 0x6d6c50
    ~CUnitResurrectTask() override;                                            // 0x6d6ca0
    int Execute() override;                                                    // 0x6d6f30

    CUnitCommand* mCommand=nullptr;                                            // +0x30, filled by archive
    ScopedWeakPtr<Unit> mTarget;                                               // +0x34
};

class CUnitOpenVendorTask final : public CCommandTask {
public:
    CUnitOpenVendorTask()=default;
    CUnitOpenVendorTask(CCommandTask&,Unit*);                                   // 0x6d7480
    ~CUnitOpenVendorTask() override;                                           // 0x6d74d0
    int Execute() override;                                                    // 0x6d7760

    CUnitCommand* mCommand=nullptr;                                            // +0x30, filled by archive
    ScopedWeakPtr<Unit> mTarget;                                               // +0x34
};

CCommandTask* KillSelfCommand(CCommandTask&);                                  // 0x6d6ac0
CUnitResurrectTask* CreateResurrectTask(CCommandTask&,Unit*);                   // 0x6d73f0
CUnitOpenVendorTask* CreateOpenVendorTask(CCommandTask&,Unit*);                 // 0x6d7cc0
} // namespace Moho
