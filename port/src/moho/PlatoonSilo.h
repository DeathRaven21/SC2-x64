#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class Unit;
class UnitWeapon;

class PlatoonAntiNukeTask final : public PlatoonTask {
public:
    PlatoonAntiNukeTask()=default;
    explicit PlatoonAntiNukeTask(PlatoonTask& parent);                          // 0x8d4550
    int Execute() override;                                                   // 0x8d4950

    ScopedWeakPtr<Unit> mLauncher;                                             // +0x40
    UnitWeapon* mWeapon=nullptr;                                               // +0x48, owned by the launcher
};

class AiSkirmishStrategicManager;
class PlatoonNukeTask final : public PlatoonTask {
public:
    PlatoonNukeTask()=default;
    explicit PlatoonNukeTask(PlatoonTask& parent);                             // 0x8fd8d0
    int Execute() override;                                                   // 0x8fdc00

    float mRange=0.f,mMissileMass=-1.f;                                       // +0x40,+0x44
    int mArmed=0,mLaunchers=0;                                                // +0x48,+0x4c
private:
    int Build(AiSkirmishStrategicManager&);
    int Launch(AiSkirmishStrategicManager&,const gpg::Vector3&);
};

class PlatoonShieldMelterTask final : public PlatoonTask {
public:
    PlatoonShieldMelterTask()=default;
    explicit PlatoonShieldMelterTask(PlatoonTask& parent);                     // 0x8ff0c0
    int Execute() override;                                                   // 0x8ff580

    float mRange=0.f,mRadius=150.f;                                           // +0x40,+0x44
    ScopedWeakPtr<Unit> mLauncher;                                             // +0x48
    ScopedWeakPtr<UnitWeapon> mWeapon;                                         // +0x50
};
} // namespace Moho
