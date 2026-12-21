#pragma once
#include "PlatoonNeuralDecision.h"
#include "PlatoonNeuralInputs.h"
#include "PlatoonSurfaceOrders.h"
#include "PlatoonTask.h"

namespace Moho {
// The land and naval controllers share the same five phases. Their travel
// checks, ability passes, target ranking and retreat delays are task specific.
class PlatoonNeuralSurfaceTask : public PlatoonTask {
protected:
    explicit PlatoonNeuralSurfaceTask(bool naval) : mOrders(naval) {}
public:
    PlatoonNeuralSurfaceTask(PlatoonTask& parent,bool naval,const CommandLine* args=nullptr);
    ~PlatoonNeuralSurfaceTask() override;                                      // 0x8ec5c0, 0x8f5160
    int Execute() override;                                                   // 0x8efd00, 0x8f8490
    void Reset();                                                             // 0x8edeb0, 0x8f6850

    NeuralSurfaceOrders mOrders;
    NeuralPlatoonDecision mDecision;
    gpg::Vector3 mGoal{},mPosition{};                                         // +0x44,+0x5c
    std::vector<gpg::Vector3> mRoute;                                         // +0x88, naval +0x84
    bool mMoving=false,mChecked=false;
    float mElapsed=0,mMergeTime=0,mAbilityTime=0,mCarrierTime=0;
    int mThinkCount=0;
    unsigned mTrainingCount=0;
    NeuralAttackData mData;                                                   // +0xd4, naval +0xc8
private:
    const CommandLine* mArguments=nullptr;
public:
    NeuralPlanFields mExtra;
private:
    int Travel(const UnitSet&,float& distance);
    void CheckAbilities(float distance);
    void CheckCarriers();
    void Merge();
    bool AtGoal() const;
    void Advance(float seconds);
    int FindRoute();
    int Move();
    int Decide();
    int Track();
    void CheckTraining();
    float PickAction();
    Unit* Enemy(const gpg::Vector3&,float radius);
};

// The executable has distinct task types and archive versions for land
// and naval attacks. Both run the same common controller in this port.
class PlatoonNeuralLandAttackTask final : public PlatoonNeuralSurfaceTask {
public:
    PlatoonNeuralLandAttackTask() : PlatoonNeuralSurfaceTask(false) {}        // 0x8ec270
    explicit PlatoonNeuralLandAttackTask(PlatoonTask& parent,const CommandLine* args=nullptr)
        : PlatoonNeuralSurfaceTask(parent,false,args) {}
};
class PlatoonNeuralNavalAttackTask final : public PlatoonNeuralSurfaceTask {
public:
    PlatoonNeuralNavalAttackTask() : PlatoonNeuralSurfaceTask(true) {}        // 0x8f4e30
    explicit PlatoonNeuralNavalAttackTask(PlatoonTask& parent,const CommandLine* args=nullptr)
        : PlatoonNeuralSurfaceTask(parent,true,args) {}
};
} // namespace Moho
