#pragma once
#include "ScopedWeakPtr.h"
#include "UserUnit.h"
#include "gpg/managed_fastvector.h"
#include <functional>
#include <vector>

namespace Moho {
class CameraImpl;
class SharedRandom;
class SpatialTree;
class STIMap;
struct UserArmyContext;

struct CameraScene {
    const SpatialTree& entities;
    const UserArmyContext& armies;
    unsigned focusArmy;
};

// One per camera. The scene is borrowed only for the duration of the update,
// while the three weak lists can survive a change of frame or a retirement.
class CameraUpdate {
public:
    void Advance(CameraImpl&,const STIMap&,float fraction,float seconds,       // 0x9be2e0
                 const CameraScene* scene=nullptr,bool cinematic=false,SharedRandom* random=nullptr);
    void RefreshVisibility(const CameraImpl&,float seconds,const CameraScene&); // 0x9bb5b0
    const auto& Entities() const { return entities; }                           // 0x9bb900
    const auto& Units() const { return units; }                                 // 0x9bb910
    const auto& FocusUnits() const { return focused; }                          // 0x9bb920
    std::vector<UserEntity*> Visible() const;

    // The frame clock at +0xc44 also drives the target transition when
    // the camera selects clock 1. Clock 0 uses a supplied frame delta.
    std::function<float()> clock;
    bool useClock=false;
    float lastTime=0,visibilityTime=0,lastRange=0;
private:
    gpg::managed_fastvector_n<ScopedWeakPtr<UserEntity>,40> entities;
    gpg::managed_fastvector_n<ScopedWeakPtr<UserUnit>,40> units,focused;
};
} // namespace Moho
