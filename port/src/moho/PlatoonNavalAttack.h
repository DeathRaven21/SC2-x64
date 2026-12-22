#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"
#include <string>
#include <vector>

namespace Moho {
class PlatoonNavalAttackTask final : public PlatoonTask {
public:
    PlatoonNavalAttackTask()=default;                                        // 0x8e1d80
    explicit PlatoonNavalAttackTask(PlatoonTask& parent);                      // 0x8e1dd0
    int Execute() override;                                                   // 0x8e2270

    gpg::Vector3 mGoal{},mPrevious{};                                         // +0x40,+0x4c
    std::vector<std::string> mNames;                                          // +0x58
    bool mMoving=false;                                                       // +0x68
    float mSearchRadius=75.f,mCarrierTime=0,mMaxRange=0;                      // +0x6c..+0x74
private:
    int Plan();
    int Engage();
    int Delay();
};
} // namespace Moho
