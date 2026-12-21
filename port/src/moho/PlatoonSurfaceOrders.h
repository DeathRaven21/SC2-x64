#pragma once
#include "PlatoonNeuralOrders.h"

namespace Moho {
// Dispatch order of the fifteen LandAttack and NavalAttack outputs.
// Ranged variants restrict the firing squads after acquiring the target.
enum class NeuralSurfaceAction : int {
    LowestHealth,Nearest,HighestCost,RangedCost,Production,RangedProduction,
    Shield,RangedShield,Commander,Defense,RangedDefense,Mobile,Engineer,
    AntiSurface,RangedAntiSurface
};

struct NeuralSurfaceOrders : NeuralPlatoonOrders {
    explicit NeuralSurfaceOrders(bool naval) : mNaval(naval) {}
    NeuralSurfaceOrders(CPlatoon&,bool naval);                                 // 0x8eda90, 0x8f6580
    bool Acquire(CPlatoon&,NeuralSurfaceAction);
    void Issue(CPlatoon&,NeuralSurfaceAction);
    static bool Ranged(NeuralSurfaceAction);
    bool InRange(const CPlatoon&) const;                                       // 0x8ec820, 0x8f53c0
    float RangeLimit() const { return mNaval?75.f:45.f; }

    AiSkirmishStrategicManager* mStrategy=nullptr;
    bool mNaval=false,mHasEngineer=false;
    float mRadius=0,mAggressiveness=1.f;
    UnitSet mUnits;
    EntityCategory mAll;
};
} // namespace Moho
