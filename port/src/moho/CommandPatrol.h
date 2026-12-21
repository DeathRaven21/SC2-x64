#pragma once
#include "AiNavigatorEnums.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "DrawBounds.h"
#include "EntitySet.h"
#include "NavigationGoal.h"
#include <limits>

namespace Moho {
class CUnitPatrolTask final : public CCommandTask,public Listener<ECommandEvent>,
                              public Listener<EAiNavigatorEvent> {
public:
    CUnitPatrolTask()=default;                                                // 0x6ecdd0
    CUnitPatrolTask(CCommandTask&,const NavigationGoal&,bool aggressive);      // 0x6ecd10
    ~CUnitPatrolTask() override;                                               // 0x6ece60
    void RebuildBox();                                                       // 0x6ed000
    bool WithinGoal() const;                                                 // 0x6ed340
    Entity* AttackTarget();                                                  // 0x6ed460
    Entity* SupportTarget(gpg::Vector3 position);                             // 0x6ed8d0
    void Begin();                                                            // 0x6edf40
    bool Interrupt();                                                        // 0x6ee100
    int Execute() override;                                                  // 0x6ee2c0
    void OnEvent(EAiNavigatorEvent) override;                                // 0x6ee420
    void OnEvent(ECommandEvent) override;                                     // 0x6ee480

    CCommandTask* mParent=nullptr;                                            // +0x48
    CUnitCommand* mCommand=nullptr;                                           // +0x4c
    NavigationGoal mGoal{{},{}};                                             // +0x50
    float mDistanceSquared=std::numeric_limits<float>::max();                  // +0x74
    bool mNavigating=false,mDone=false,mAggressive=false;                    // +0x78..+0x7a
    draw::Box3f mBox{};                                                       // +0x7c
    unsigned mTicks=0;                                                       // +0xb8
    EntitySet mReclaimed;                                                     // +0xc0
};

CUnitPatrolTask* CreatePatrolTask(CCommandTask&,const NavigationGoal&,bool aggressive);
CUnitPatrolTask* CreateFormPatrolTask(CCommandTask&,const NavigationGoal&);
void COMMAND_RegisterPatrolTask();
} // namespace Moho
