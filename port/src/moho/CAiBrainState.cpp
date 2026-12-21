#include "CAiBrain.h"
#include "AiBrainSkirmishState.h"
#include "InstanceCounter.h"
#include "AiSkirmishStrategicManager.h"
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CAiBrain"};
}
AiBrainSkirmishState::AiBrainSkirmishState() { counter.Update(1); }
AiBrainSkirmishState::~AiBrainSkirmishState() {
    mNetworks.clear();
    mStrategic.reset();
    mConditions.reset();
    mPositionQuery.reset();
    for (int i=5;i>=0;--i) mStages[i].reset();
    mPersonality.reset();
    counter.Update(-1);
}
int CAiBrain::InstanceCount() { return counter.Update(0); }

CAiBrain::CAiBrain() : mSkirmish(std::make_unique<AiBrainSkirmishState>()) {}
CAiBrain::~CAiBrain()=default;

NeuralNetwork* CAiBrain::FindNeuralNetwork(const std::string& name) const {
    auto& networks=mSkirmish->mNetworks;
    auto it=networks.find(name);
    return it==networks.end() ? nullptr:it->second.get();
}

NeuralNetwork& CAiBrain::AddNeuralNetwork(const std::string& name,int inputs,int hidden,int outputs) {
    if (auto* existing=FindNeuralNetwork(name)) return *existing;
    if (!mSim) throw std::logic_error("neural network needs a simulation");
    auto net=std::make_unique<NeuralNetwork>();
    net->Init(*mSim,name,inputs,hidden,outputs);
    return *mSkirmish->mNetworks.emplace(name,std::move(net)).first->second;
}

void CAiBrain::RemoveNeuralNetwork(const std::string& name) {
    mSkirmish->mNetworks.erase(name);
}
} // namespace Moho
