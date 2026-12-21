#pragma once
#include "CommandTask.h"
#include "CommandList.h"

namespace Moho {
class CUnitFerryTask final : public CCommandTask {
public:
    CUnitFerryTask()=default;
    CUnitFerryTask(CCommandTask&,const gpg::Vector3&);                         // 0x6dd0d0
    CUnitFerryTask(CCommandTask&,Unit&);                                        // 0x6dd330
    ~CUnitFerryTask() override;                                                // 0x6dd630
    CommandUnits SelectPassengers();                                          // 0x6dd720
    bool FactoryPending();                                                     // 0x6ddb60
    bool PickUp();                                                             // 0x6ddd70
    CUnitCommandList Route();                                                  // 0x6dded0
    void Forward();                                                            // 0x6de0f0
    void Unload();                                                             // 0x6de250
    void Back();                                                               // 0x6de450
    void ReturnToStart();                                                      // 0x6de600
    int Execute() override;                                                    // 0x6de770

    CCommandTask* mParent=nullptr;                                             // +0x30
    int mIndex=0;                                                              // +0x34
    bool mFollowing=false;                                                     // +0x38
    gpg::Vector3 mStart{};                                                     // +0x3c
    ScopedWeakPtr<Unit> mGuarded,mFactory,mBeacon;                              // +0x48,+0x50,+0x58
};
} // namespace Moho
