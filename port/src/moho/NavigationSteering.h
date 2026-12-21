#pragma once
#include "SimulationCoords.h"
#include <cstdint>

namespace Moho {
// Agent parameters come from the descriptor at [agent+8]. The goal and
// integration state belong to the agent itself.
struct NavigationSteering {
    float mMaxSpeed=0;                                                        // descriptor +0x10
    float mBrake=0;                                                           // descriptor +0x18
    float mTurnRate=0;                                                        // descriptor +0x24
    bool mTurnFirst=false;                                                    // descriptor +0x28

    std::uint8_t mFlags21=0;
    float mSpeed=0;                                                           // +0x3c
    unsigned mGroupIndex=0;                                                   // +0x48
    std::uint8_t mFormationRow=0,mFlags4D=0,mUnknown55=0;                     // +0x4c,+0x4d,+0x55
    SCoordsVec2 mGoal{};                                                      // +0x60
    float mDistanceSquared=0;                                                 // +0x70
    std::uint8_t mFlags74=0,mFlags80=0;
    SCoordsVec2 mVelocity{};                                                  // +0x90
    SCoordsVec2 mUnknownE8{};                                                 // +0xe8
    float mAccel=0;                                                           // descriptor +0x14
    float mUnknown08=0,mUnknown0C=0,mUnknown1C=0,mUnknown20=0,mUnknown2C=0;     // descriptor
    std::uint8_t mCostIncrement=0,mFlags36=0;                                 // descriptor +0x34,+0x36
};
} // namespace Moho
