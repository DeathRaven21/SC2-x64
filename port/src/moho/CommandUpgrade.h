#pragma once
#include "BuildTaskHelper.h"
#include "CommandTask.h"

namespace Moho {
bool InstantBuild(Sim&);                                                     // 0x18d8b80

class CUnitUpgradeTask final : public CCommandTask {                           // 0x1369164
public:
    CUnitUpgradeTask()=default;                                               // 0x6c2df0
    CUnitUpgradeTask(CCommandTask&,RUnitBlueprint&);                          // 0x6c2e50
    ~CUnitUpgradeTask() override;                                             // 0x6c2ef0
    int Execute() override;                                                   // 0x6c32d0

    RUnitBlueprint* mBlueprint=nullptr;                                       // +0x30
    CBuildTaskHelper mBuild;                                                  // +0x34
    ScopedWeakPtr<Unit> mReplacement;                                        // +0x74
};
} // namespace Moho
