#pragma once
#include "BuildTaskHelper.h"
#include "CommandTask.h"

namespace Moho {
class CUnitCommand;

class CFactoryBuildTask final : public CCommandTask {                          // 0x1369204
public:
    CFactoryBuildTask()=default;                                              // 0x6c4a70
    CFactoryBuildTask(CCommandTask&,RUnitBlueprint&,CUnitCommand*,Unit*);       // 0x6c4ae0
    ~CFactoryBuildTask() override;                                            // 0x6c4bd0
    int Execute() override;                                                   // 0x6c5350
    void Forward(Unit&,bool afterTransport);                                  // 0x6c4f00,0x6c5110

    CCommandTask* mParent=nullptr;                                            // +0x30
    RUnitBlueprint* mBlueprint=nullptr;
    CBuildTaskHelper mBuild;                                                  // +0x38
    ScopedWeakPtr<Unit> mAssistFactory;                                       // +0x78
    int mUnknown80=0;
    bool mHadCommand=false;
    ScopedWeakPtr<CUnitCommand> mCommand;                                      // +0x88
};
} // namespace Moho
