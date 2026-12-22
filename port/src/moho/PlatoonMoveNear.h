#pragma once
#include "Platoon.h"
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class PlatoonMoveNearTask final : public PlatoonTask {
public:
    PlatoonMoveNearTask()=default;
    PlatoonMoveNearTask(PlatoonTask&,gpg::Vector3,ESquadClass,float);        // 0x8d3ab0
    int Execute() override;                                                   // 0x8d37d0

    gpg::Vector3 mGoal{};                                                     // +0x40
    float mRadius=0;                                                          // +0x4c
    ESquadClass mSquad{};                                                     // +0x50
};
} // namespace Moho
