#pragma once
#include "CommandList.h"
#include "SkirmishEnums.h"
#include "Task.h"

namespace Moho {
class CPlatoon;
class Sim;
class RootPlatoonTask;

enum EPlatoonResult : int {};
constexpr ESkirmishPlatoonTaskType NoPlatoonTask=ESkirmishPlatoonTaskType(38);

// Attached children are owned by the task thread. The root task is owned
// by the platoon, which removes its thread's tasks before deleting the root.
class PlatoonTask : public CTask {
public:
    PlatoonTask();                                                            // 0x900540
    explicit PlatoonTask(CPlatoon&);                                          // 0x9003f0
    explicit PlatoonTask(PlatoonTask* parent);                                // 0x900480
    ~PlatoonTask() override;                                                  // 0x900670
    void PruneCommands();                                                     // 0x9005d0
    static int InstanceCount();                                               // 0x901310

    CPlatoon* mPlatoon=nullptr;                                               // +0x1c
    Sim* mSim=nullptr;                                                       // +0x20
    int mPhase=0;                                                            // +0x24
    EPlatoonResult* mParentResult=nullptr;                                    // +0x28
    CUnitCommandList mCommands;                                               // +0x2c
    EPlatoonResult mResult{};                                                 // +0x3c
};

class PlatoonTaskFactory {
public:
    virtual ~PlatoonTaskFactory()=default;
    // Construct the selected plan on the parent's thread. Neural bomber
    // and neural air attack use the same factory at 0x8e9530.
    virtual void Start(RootPlatoonTask&,ESkirmishPlatoonTaskType)=0;
};

class RootPlatoonTask final : public PlatoonTask {
public:
    RootPlatoonTask()=default;                                                // 0x900e10
    explicit RootPlatoonTask(CPlatoon&,PlatoonTaskFactory* =nullptr);          // 0x9008f0
    ~RootPlatoonTask() override;                                              // 0x900980
    int Execute() override;                                                   // 0x9009e0
    void Select(ESkirmishPlatoonTaskType);                                    // 0x900d40
    void Resume();                                                           // 0x900dd0
    ESkirmishPlatoonTaskType mType=NoPlatoonTask;                             // +0x40
    PlatoonTaskFactory* mFactory=nullptr;                                     // borrowed
};

class PlatoonWaitTask final : public PlatoonTask {
public:
    PlatoonWaitTask()=default;
    explicit PlatoonWaitTask(PlatoonTask& parent) : PlatoonTask(&parent) {}   // 0x90ace0
    int Execute() override;                                                   // 0x90abe0
    float mSeconds=3.f;
};
} // namespace Moho
