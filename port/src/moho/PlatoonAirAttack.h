#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"
#include <string>
#include <vector>

namespace Moho {
class Unit;
class PlatoonAirAttackTask final : public PlatoonTask {
public:
    PlatoonAirAttackTask()=default;                                           // 0x8c4280
    explicit PlatoonAirAttackTask(PlatoonTask& parent);                        // 0x8c42f0
    int Execute() override;                                                   // 0x8c4880

    ScopedWeakPtr<Unit> mTarget;                                              // +0x40
    gpg::Vector3 mGoal{},mPrevious{};                                         // +0x48,+0x54
    std::vector<std::string> mNames;                                          // +0x60
    bool mMoving=false;                                                       // +0x70
    float mSearchRadius=150.f;                                                // +0x74
    float mMergeTime=0,mTravelTime=0,mTargetTime=0,mCarrierTime=0;           // +0x78..+0x84
private:
    int Delay();
    int Plan();
    int Engage();
};
} // namespace Moho
