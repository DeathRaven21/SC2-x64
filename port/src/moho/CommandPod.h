#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"

namespace Moho {
class CommandTaskFactory;

class CUnitPodAssist final : public CCommandTask {
public:
    CUnitPodAssist()=default;
    explicit CUnitPodAssist(CCommandTask&);                                    // 0x6ef3f0
    ~CUnitPodAssist() override;                                                // 0x6ef530
    int Execute() override;                                                    // 0x6effa0
    void Release();                                                            // 0x6ef880
    bool HasNextOrder() const;                                                 // 0x6efa30
    bool AssistNearby();                                                       // 0x6efa60
    bool AssistPlatform();                                                     // 0x6efe70

    CCommandTask* mParent=nullptr;                                             // +0x30
    ScopedWeakPtr<Unit> mPlatform;                                            // +0x34
private:
    CommandTaskFactory& Factory() const;
};

class CUnitPodDock final : public CCommandTask {
public:
    CUnitPodDock()=default;                                                   // 0x6f0470
    explicit CUnitPodDock(CCommandTask&);                                      // 0x6f0490
    ~CUnitPodDock() override;                                                  // 0x6f05b0
    int Execute() override;                                                    // 0x6f08d0
    void Release();                                                            // 0x6f0ce0

    CCommandTask* mParent=nullptr;                                             // +0x30
    ScopedWeakPtr<Unit> mPlatform;                                            // +0x34
};

void COMMAND_RegisterPodTasks();
} // namespace Moho
