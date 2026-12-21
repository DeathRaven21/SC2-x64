#pragma once
#include "PlatoonNeuralDecision.h"
#include "PlatoonNeuralOrders.h"
#include "PlatoonNeuralInputs.h"
#include "PlatoonTask.h"

namespace Moho {
class NeuralNetwork;

// Both air and bomber plans use the same task. The root type controls
// filtering and selects the network name when mOrders is constructed.
class PlatoonNeuralAirTask final : public PlatoonTask {
public:
    PlatoonNeuralAirTask()=default;                                          // 0x8e3e40
    explicit PlatoonNeuralAirTask(PlatoonTask& parent,const CommandLine* args=nullptr);
    ~PlatoonNeuralAirTask() override;                                         // 0x8e41b0
    int Execute() override;                                                   // 0x8e7570
    void Reset();                                                             // 0x8e5930

    NeuralAirOrders mOrders;
    NeuralPlatoonDecision mDecision;
    gpg::Vector3 mGoal{},mPosition{};                                         // +0x44,+0x5c
    std::vector<gpg::Vector3> mRoute;                                         // +0x84
    bool mMoving=false,mChecked=false;                                        // +0x94,+0x95
    float mElapsed=0,mMergeTime=0,mCarrierTime=0;                             // +0xa8,+0xac,+0xb4
    int mThinkCount=0;                                                        // +0xbc
    NeuralAttackData mData;                                                   // +0xe4,+0xf4,+0x104,+0x114
    unsigned mTrainingCount=0;                                                // +0x150
private:
    int CheckTeleport(const UnitSet&);
    void Merge();
    void CheckCarriers();
    bool AtGoal() const;
    void Advance(float);
    int FindRoute();
    int Move();
    int Decide();
    int Track();
    float PickAction();
    void CheckTraining();
    const CommandLine* mArguments=nullptr;
public:
    NeuralPlanFields mExtra;
};
} // namespace Moho
