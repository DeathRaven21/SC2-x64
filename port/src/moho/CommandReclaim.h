#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "UnitEconomy.h"

namespace Moho {
class CUnitReclaimTask final : public CCommandTask, public Listener<ECommandEvent> {
public:
    CUnitReclaimTask()=default;                                               // 0x6f19e0
    CUnitReclaimTask(CCommandTask&,Entity*,gpg::Vector3);                      // 0x6f1a40
    ~CUnitReclaimTask() override;                                             // 0x6f31c0
    int Execute() override;                                                   // 0x6f1ef0
    void SetActive(bool);                                                     // 0x6f3060
    void OnEvent(ECommandEvent) override;                                     // 0x6f30a0

    CUnitCommand* mCommand=nullptr;                                            // +0x3c
    ScopedWeakPtr<Entity> mTarget;                                            // +0x40
    bool mPositionOnly=false;                                                 // +0x48
    gpg::Vector3 mPosition{};                                                  // +0x4c
    bool mActive=false;                                                       // +0x58
    std::unique_ptr<CEconRequest> mRequest;                                    // +0x5c
    float mIncrement=0;                                                       // +0x60
    SEconValue mYield{};                                                       // +0x64
private:
    enum State { Approach, InRange, Dismantle, Prepare, Collect };
    void MoveClear(gpg::Vector3,unsigned width,unsigned depth);
    int DismantleUnit(Unit&,float separation);
    int BeginCollection(Entity&);
    int CollectValue(Entity&);
    int Done(EAiResult);
};
} // namespace Moho
