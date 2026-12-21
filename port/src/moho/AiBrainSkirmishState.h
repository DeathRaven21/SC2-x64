#pragma once
#include "NeuralNetwork.h"
#include "AiPersonality.h"
#include "PositionQuery.h"
#include "AiSkirmishConditions.h"
#include <map>
#include <string>
#include <vector>
#include <memory>

namespace Moho {
class AiSkirmishGlobalUtility;
class AiSkirmishStrategicManager;
// These objects belong to one brain. The simulation and the Lua VM can
// be shared by several brains, even when they use identical network names.
struct AiBrainSkirmishState {
    AiBrainSkirmishState();
    ~AiBrainSkirmishState();
    std::map<std::string,std::unique_ptr<NeuralNetwork>> mNetworks;              // +0x78
    std::unique_ptr<AiSkirmishConditions> mConditions;                       // +0xd0
    std::unique_ptr<PositionQuery> mPositionQuery;                            // +0xd8
    std::unique_ptr<CAiPersonality> mPersonality;
    std::unique_ptr<CTaskStage> mStages[6];
    std::unique_ptr<AiSkirmishGlobalUtility>* mGlobalOwner=nullptr; // borrowed from simulation boot
    std::unique_ptr<AiSkirmishStrategicManager> mStrategic;                      // +0xd4
};
} // namespace Moho
