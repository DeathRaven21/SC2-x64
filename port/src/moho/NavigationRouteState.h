#pragma once
#include "SimulationCoords.h"
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

namespace Moho {
struct PathGrid;
struct NavigationDirections;
struct NavigationPathLayer;
struct NavigationCostField;
class NavigationGroupPlanner;

struct NavigationRouteStart {
    SOCellPos mCell{};
    std::uint16_t mCost=0xffff;
};

struct NavigationRouteState {
    const PathGrid* mActiveCosts=nullptr;                                     // +0x64
    const PathGrid* mDirections=nullptr;                                      // +0x6c, published
    EPathMoveType mType=PMT_Invalid;                                          // +0x00, byte
    SOCellPos mRequested{-1,-1},mGoalCell{-1,-1};                            // +0x01,+0x05
    std::uint8_t mRegion=255;                                                  // +0x09
    SCoordsVec2 mGoal{};                                                      // +0x0c
    std::uint8_t mFlags18=0;
    std::uint8_t mDelayTicks=0,mRemainingTicks=0,mReuseRadius=0;             // +0x1c,+0x1d,+0x28
    SOCellPos mMin{},mMax{},mStartMin{},mStartMax{};                // +0x34..+0x43
    std::map<std::uint32_t,NavigationRouteStart> mStarts;                       // +0x44
    const PathGrid* mRegions=nullptr;                                         // +0x5c
    const PathGrid* mCosts=nullptr;                                           // +0x60 (full grid)
    NavigationGroupPlanner* mPlanner=nullptr;                                 // +0x78
    NavigationCostField* mField=nullptr;                                      // +0x30
    const PathGrid* mPreviousDirections=nullptr;                              // +0x68
    std::uint8_t mPreviousFlags=0,mUnknown1A=0,mFlags19=0;
    bool mAllowPriority=false;                                                // route manager bit 1
    unsigned mLastTick=0,mSolverId=0;                                       // +0x14,+0x2c
    std::shared_ptr<NavigationPathLayer> mCostLayer,mRegionLayer;
    std::shared_ptr<NavigationDirections> mDirectionStorage;
    std::vector<SOCellPos> mObstacles;                                        // +0x70
    int mExtent=0,mEstimate=0;                                               // +0x20, +0x24
};
} // namespace Moho
