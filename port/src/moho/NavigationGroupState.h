#pragma once
#include "SimulationCoords.h"
#include <cstdint>
#include <memory>
#include <vector>
#include <deque>

namespace Moho {
class NavigationAgent;
class NavigationRoute;
struct PathGrid;

struct NavigationGroupSlot {
    NavigationAgent* mAgent=nullptr;
    SCoordsVec2 mGoal{};                                                      // +0x24
    std::uint8_t mFlags35=0;
    std::uint8_t mSize=0,mUnknown09=0;                                        // +0x08
    unsigned mSlotId=0;                                                       // +0x04
    SCoordsVec2 mOffset{},mUnknown14{},mPrevious{};                            // +0x0c..+0x20
    float mUnknown2C=1,mDistanceSquared=1;
    std::uint8_t mUnknown34=0;
};
struct NavigationGroupState {
    std::weak_ptr<NavigationRoute> mRoute;                                     // +0x0c
    const PathGrid* mCosts=nullptr;                                           // +0x10
    SOCellPos mPreviousCell{};                                                // +0x20
    std::uint8_t mLimit=0;                                                    // +0x2c
    float mHeading=0;                                                         // +0x34
    SOCellPos mGoalCell{-1,-1};                                               // +0x3c
    std::uint8_t mUnknown4D=0,mFlags60=0,mUnknown6C=0;
    alignas(float) SOCellPos mSlotMin{},mSlotMax{};                           // +0x6d,+0x71
    std::uint8_t mUnknown75=0;
    std::uint16_t mUnknown78=0;
    std::vector<NavigationGroupSlot> mSlots;                                  // +0x84, includes sentinel
    std::deque<unsigned> mFree;
    std::vector<unsigned> mOrder;                                              // active slot indices
    unsigned mId=0;
    std::uint8_t mUnknown09=1,mUnknown54=0;
    float mUnknown40=1,mUnknown44=0,mUnknown48=0,mUnknown50=1.5f;
    float mUnknown5C=100,mUnknown64=4,mUnknown68=0;
    std::uint16_t mUnknown76=0,mUnknownAC=0;
};
} // namespace Moho
