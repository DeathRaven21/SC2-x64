#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"
#include <string>
#include <vector>

namespace Moho {
class Unit;
class PlatoonLandAttackTask final : public PlatoonTask {
public:
    PlatoonLandAttackTask()=default;                                          // 0x8de430
    explicit PlatoonLandAttackTask(PlatoonTask& parent);                       // 0x8de4b0
    int Execute() override;                                                   // 0x8deab0
    void Reset();                                                             // 0x8dea90

    gpg::Vector3 mGoal{},mPrevious{};                                         // +0x40,+0x4c
    std::vector<std::string> mNames;                                          // +0x58
    std::vector<gpg::Vector3> mRoute;                                         // +0x68
    bool mMoving=false;                                                       // +0x78
    float mSearchRadius=0;                                                    // +0x7c
    ScopedWeakPtr<Unit> mTarget;                                              // +0x80
    float mTravelTime=0,mMergeTime=0,mTargetTime=0;                          // +0x88..+0x90
private:
    int Plan();
    int Move();
    int Engage();
};
} // namespace Moho
