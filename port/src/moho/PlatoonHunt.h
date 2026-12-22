#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
bool SelectPlatoonStart(CPlatoon&,gpg::Vector3& goal,bool allowFallback);

class PlatoonHuntTask : public PlatoonTask {
public:
    PlatoonHuntTask()=default;
    explicit PlatoonHuntTask(PlatoonTask& parent);                             // 0x8db470
    int Execute() override { return Hunt(false); }                             // 0x8db860

    bool mMoving=false;                                                        // +0x40
    gpg::Vector3 mGoal{};                                                      // +0x44
    float mSearchRadius=0;                                                     // +0x50
protected:
    int Hunt(bool naval);
private:
    bool AttackContact();
};

class PlatoonNavalHuntTask final : public PlatoonHuntTask {
public:
    using PlatoonHuntTask::PlatoonHuntTask;                                    // 0x8dbdc0
    int Execute() override { return Hunt(true); }                              // 0x8dc1b0
};
} // namespace Moho
