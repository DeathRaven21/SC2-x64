#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class PlatoonTransportAttackTask final : public PlatoonTask {
public:
    PlatoonTransportAttackTask()=default;                                     // 0x902a30
    explicit PlatoonTransportAttackTask(PlatoonTask& parent);                  // 0x901ef0
    int Execute() override;                                                   // 0x902310

    bool mMoving=false;                                                       // +0x40
    gpg::Vector3 mGoal{};                                                     // +0x44
    float mSearchRadius=0;                                                    // +0x50
private:
    int Attack();
    int Move();
};
} // namespace Moho
