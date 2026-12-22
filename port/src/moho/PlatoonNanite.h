#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;
class PlatoonRogueNaniteTask final : public PlatoonTask {
public:
    PlatoonRogueNaniteTask()=default;
    explicit PlatoonRogueNaniteTask(PlatoonTask& parent);                      // 0x8d5fe0
    int Execute() override;                                                   // 0x8d6490

    ScopedWeakPtr<Unit> mTarget;                                               // +0x40
    float mThreshold=0.f;                                                      // +0x48
};
} // namespace Moho
