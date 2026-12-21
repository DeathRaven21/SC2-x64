#pragma once
#include "CommandCosts.h"
#include "SimulationEnums.h"
#include <array>
#include <list>
#include <memory>

namespace Moho {
class UnitWeapon;

struct SSiloBuildInfo {                                                       // 0x68d660
    UnitWeapon* weapon=nullptr;
    int ammo=0,capacity=0;
};

// The RTTI registers the type only. Stage values come from the jump table
// at 0x68de14. Transitions intentionally consume separate simulation ticks.
enum ESiloBuildStage : int { SiloIdle=0,SiloStart=1,SiloBuilding=2,SiloComplete=3 };

void SILO_RegisterReflection();
std::unique_ptr<IAiSiloBuild> CreateAiSiloBuild(Unit&);                       // 0x68e210

class CAiSiloBuildImpl final : public IAiSiloBuild {                          // 0x13676f0
public:
    CAiSiloBuildImpl()=default;                                                // 0x68de30
    explicit CAiSiloBuildImpl(Unit&);                                          // 0x68d890
    ~CAiSiloBuildImpl() override=default;                                      // 0x68dea0
    void RefreshWeapons() override;                                            // 0x68d960
    bool IsBuilding(int slot) const override;                                  // 0x68da40
    bool Full(int slot) override;                                              // 0x68da60
    int Queued(int slot) const override;                                                // 0x68da90
    int Ammo(int slot) override { return mInfo.at(slot).ammo; }                // 0x68dab0
    int Capacity(int slot) const override { return mInfo.at(slot).capacity; }            // 0x68dac0
    void ChangeAmmo(int slot,int delta);                                       // 0x68dad0
    bool Build(int slot) override;                                             // 0x68daf0
    void Cancel();                                                            // 0x68db40
    UnitWeapon* Weapon(int slot) const override { return mInfo.at(slot).weapon; } // 0x68dbf0
    const RWeaponBlueprint* WeaponBlueprint(int slot) override;
    void Tick() override;                                                      // 0x68dc00

    Unit* mUnit=nullptr;                                                       // +0x04
    std::array<SSiloBuildInfo,3> mInfo{};                                     // +0x08
    std::list<ESiloType> mQueue;                                              // +0x2c
    ESiloBuildStage mStage=SiloIdle;                                          // +0x38
    float mIncrement=1;                                                       // +0x3c
};
} // namespace Moho
