#pragma once
#include "AnimTree.h"
#include "AnimationManipulator.h"
#include "UnitAnimationMap.h"
#include "UnitCostumes.h"
#include <memory>

namespace Moho {
class Unit;
struct ResourceFactoryHost;

// The actor owns the player. Swapping meshes retires the actor and clears
// both weak player links before another player is installed.
struct UnitAnimationState {
    std::unique_ptr<UnitAnimationMap> map;                                     // +0x83c
    std::unique_ptr<CAnimTree> tree;                                           // +0x830
    ScopedWeakPtr<CAnimationManipulator> player;                               // +0x834
    std::unique_ptr<UnitCostumes> costumes;                                    // +0x840
};

void InitializeUnitAnimation(Unit&,ResourceFactoryHost* host=nullptr);          // 0x7960fe..0x7962a9
void RefreshUnitCostume(Unit&,ResourceFactoryHost* host=nullptr);               // 0x7a1580
void ApplyCostumes(UnitCostumes&,ResourceFactoryHost* host=nullptr);            // 0x7af810
} // namespace Moho
