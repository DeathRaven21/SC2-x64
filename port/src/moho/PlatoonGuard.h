#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;

// Land and naval base guards share their complete order sequence. The air
// plan uses different categories and omits a return leg to the zero vector.
class PlatoonBaseGuardTask : public PlatoonTask {
public:
    PlatoonBaseGuardTask(PlatoonTask&,ESkirmishPlatoonTaskType);
    int Execute() override;

    ScopedWeakPtr<Unit> mTarget;                                              // +0x40
    int mTicks=0;                                                            // +0x48
protected:
    explicit PlatoonBaseGuardTask(bool air) : mAir(air) {}
private:
    bool mAir;
};

// The original stores the guard role in the class identity. This also
// selects the archive version when a child is saved through its thread.
class PlatoonAirGuardBaseTask final : public PlatoonBaseGuardTask {
public:
    PlatoonAirGuardBaseTask() : PlatoonBaseGuardTask(true) {}
    explicit PlatoonAirGuardBaseTask(PlatoonTask& parent)
        : PlatoonBaseGuardTask(parent,ESKIRMISHPLATOONTASK_AirGuardBase) {}
};
class PlatoonLandGuardBaseTask final : public PlatoonBaseGuardTask {
public:
    PlatoonLandGuardBaseTask() : PlatoonBaseGuardTask(false) {}
    explicit PlatoonLandGuardBaseTask(PlatoonTask& parent)
        : PlatoonBaseGuardTask(parent,ESKIRMISHPLATOONTASK_LandGuardBase) {}
};
class PlatoonNavalGuardBaseTask final : public PlatoonBaseGuardTask {
public:
    PlatoonNavalGuardBaseTask() : PlatoonBaseGuardTask(false) {}
    explicit PlatoonNavalGuardBaseTask(PlatoonTask& parent)
        : PlatoonBaseGuardTask(parent,ESKIRMISHPLATOONTASK_NavalGuardBase) {}
};

class AiSkirmishBase;
class PlatoonExpansionGuardTask final : public PlatoonTask {
public:
    PlatoonExpansionGuardTask()=default;
    explicit PlatoonExpansionGuardTask(PlatoonTask&);                         // 0x8e0880, 0x8e0ba0
    int Execute() override;                                                  // 0x8e0d20

    AiSkirmishBase* mExpansion=nullptr;                                       // +0x40
    float mRange=0.f;                                                        // +0x44
    bool mBacking=false;                                                     // +0x48
    ScopedWeakPtr<Unit> mTarget;                                              // +0x4c
    int mTicks=0;                                                            // +0x54
private:
    int Return(AiSkirmishBase*);
    int Travel();
    int Defend();
};
} // namespace Moho
