#pragma once
#include "Task.h"

namespace Moho {
class AiSkirmishStrategicManager;

// The strategic manager contributes a non-owning task to stage 4.
class AiSkirmishStrategicTask : public CTask {
public:
    explicit AiSkirmishStrategicTask(AiSkirmishStrategicManager& strategy)
        : CTask(nullptr),mStrategy(strategy) {}
    int Execute() override;                                                   // 0x9607f0
    void UpdateBases();                                                       // 0x960e50
    int mTargetTicks=0,mLeaderTicks=0,mThreatTicks=0;                         // +0xa0,+0xa4,+0xa8
private:
    AiSkirmishStrategicManager& mStrategy;
};
} // namespace Moho
