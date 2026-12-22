#pragma once
#include "SimulationCoords.h"
#include "NavigationSteering.h"
#include "NavigationGroupState.h"
#include "NavigationRouteState.h"
#include "gpg/DListNode.h"
#include <cstdint>
#include <memory>

namespace Moho {
class NavigationAgent;
struct PathGrid;
class AgentIndex {
public:
    using VisitPair=void (*)(void*,NavigationAgent&,NavigationAgent&);
    virtual ~AgentIndex()=default;
    virtual void Attach(NavigationAgent&)=0;
    virtual void Detach(NavigationAgent&) noexcept=0;
    virtual bool Move(NavigationAgent&,SCoordsVec2)=0;                        // 0xb58d00
    virtual void Pairs(NavigationAgent&,VisitPair,void*)=0;                   // 0xb59140
};

struct NavigationLink : gpg::DListNode {
    explicit NavigationLink(NavigationAgent* a) : agent(a) {}
    NavigationLink(const NavigationLink&)=delete;
    NavigationLink& operator=(const NavigationLink&)=delete;
    NavigationAgent* agent;
};

class NavigationRoute {
public:
    virtual ~NavigationRoute()=default;
    virtual void CheckBlockage(SOCellPos)=0;                                  // 0xb4e210
    // Two request handles can point at the same path. Units retain the
    // handle while the manager can change which path supplies its data.
    NavigationRouteState& State() { return *mPath; }
    const NavigationRouteState& State() const { return *mPath; }
protected:
    std::shared_ptr<NavigationRouteState> mPath=std::make_shared<NavigationRouteState>();
};
std::uint8_t PathDirectionIndex(SCoordsVec2);                                 // 0xb5a350

class NavigationGroup {
public:
    float mUnknown58=0;                                                       // +0x58, jump and teleport range bonus
    std::uint8_t mType=0,mFlags=0;                                           // +0x08 and +0x0a
    bool mFlag09=false;                                                       // +0x09
    unsigned mAgentCount=0;                                                 // entries minus free slots and sentinel
    unsigned mSyncTick=0;                                                    // +0xa8
    std::uint8_t mSyncFlags=0;                                                // +0xae
    float mSlotGridSize=1;                                                    // per-manager copy of 0x1520588
    std::uint8_t SlotWidth(float radius) const {                               // 0xb380d0
        float width=radius*2.f/mSlotGridSize;
        return std::uint8_t(width>=1.f && width<0x1p31f ? int(width):1);
    }
    NavigationAgent* mLeader=nullptr;                                         // +0x04
    SCoordsVec2 mLeaderPosition{};                                            // +0x14
    SOCellPos mLeaderCell{};                                                  // +0x1c
    SCoordsVec2 mForwardPoint{};                                              // +0x24
    float mForwardDistance=0;                                                 // +0x30
    float mHeading=0;                                                         // +0x38
    std::uint8_t mPlacementFlags=0;                                           // +0x4c
    NavigationGroupState mState;
    void UpdateLeader(const gpg::Vector3&);                                   // 0xb3d950
    void SetSyncTick(unsigned tick) { mSyncTick=tick; }                        // 0x6e0050
    unsigned SyncTick() const { return mSyncTick; }                            // 0x6e0060
    void SetSyncReady(bool value) {                                           // 0x6e0070
        mSyncFlags=std::uint8_t((mSyncFlags&~1u)|unsigned(value));
    }
    bool SyncReady() const { return (mSyncFlags&1)!=0; }                       // 0x6e0090
};

// The path manager owns the groups. An expired group cannot be used to
// join another unit. The speed-through-goal flag is bit zero at +0x54.
class NavigationAgent {
public:
    virtual ~NavigationAgent() { if (mIndex) mIndex->Detach(*this); }
    virtual void JoinGroup(const std::weak_ptr<NavigationGroup>&)=0;           // 0xb37ac0
    bool HasGroup() const { return !mGroup.expired(); }                       // 0x6d3930

    std::uint8_t mTag=0;                                                      // [agent+8]+0x35
    std::uint8_t mDebugFlags=0;                                               // +0x04
    std::weak_ptr<NavigationGroup> mGroup;                                     // +0x44
    float mUnknown50=0;
    std::uint8_t mFlags=0;                                                    // +0x54
    float mUnknown6C=0;
    float mHeading=0;                                                         // +0x38
    float mFacingX=0,mFacingZ=0;                                             // +0x58, +0x5c
    std::uint8_t mMotionFlags=0;                                              // +0x40
    SOCellPos mGoalCell{};                                                    // +0x68
    SOCellPos mCell{};                                                       // +0x19
    int mUnknown28=0;                                                        // +0x28
    gpg::Vector3 mPosition{};                                                 // +0x0c/+0x14/+0x10
    std::uint8_t mPositionFlags=0;                                            // +0x18
    SOCellPos mPreviousCell{};                                                // +0x1d
    float mUnknown24=0;                                                       // +0x24
    SCoordsVec2 mDirection{};                                                 // +0x2c
    float mCurrentHeading=0;                                                  // +0x34
    std::uint8_t mUnknown56=0;                                                // +0x56
    std::uint8_t mFlagsA0=0,mFlagsA8=0,mUnknownA9=0;
    const PathGrid* mCosts=nullptr;                                           // +0xac
    const PathGrid* mRegions=nullptr;                                         // +0xb0
    AgentIndex* mIndex=nullptr;                                               // +0xd4

    std::shared_ptr<NavigationRoute> mRoutes[2];                               // +0x78, +0x7c
    SCoordsVec2 mCorrection{};                                                // +0x98
    float mUnknownDC=0;

    // Linked into one spatial bucket. The independent binding link keeps
    // the index and agent lifetimes safe even while the cell is invalid.
    NavigationLink mBucket{this},mBinding{this};                              // +0xb4
    SOCellPos mIndexCell{-1,-1};                                              // +0xbc
    std::uint16_t mIndexLevel=0xffff,mBucketId=0xffff;                       // +0xc0, +0xc2
    std::uint16_t mNeighborBuckets[4]{};                                      // +0xc4
    unsigned mIndexMask=~0u;                                                  // +0xcc
    float mRadius=0,mPadding=0;                                               // [agent+8] +0 and +0x30
    SCoordsVec2 mPush{};                                                      // +0xe0
    std::uint16_t mUnknownF0=0,mUnknownF2=0;

    NavigationSteering mSteering;
    unsigned mCollisionMask=0;                                                // +0x84
    SCoordsVec2 mDisplacement{};                                              // +0x88
    float mUnknownA4=0;
    std::uint8_t mFlagsD8=0;
    std::uint8_t mPriority=0,mUnknown05=0;                                    // [agent+8] +4, +5

    std::uint32_t mAgentId=0;                                                 // +0x00

    void SetSpeedScale(float scale) {                                         // 0xb36360
        mSteering.mUnknown0C=scale;
        mSteering.mMaxSpeed=scale*mSteering.mUnknown08;
        if (auto group=mGroup.lock()) group->mFlags|=0x10;
    }
    float IndexRadius() const { return mPadding+mRadius; }

    std::shared_ptr<NavigationRoute> FirstRoute() const {                     // 0xb37290
        return mRoutes[0] ? mRoutes[0]:mRoutes[1];
    }
    std::shared_ptr<NavigationRoute> ActiveRoute() const;                      // 0xb37210
    bool RecheckCell(bool placement);                                         // 0xb454b0
    void StorePosition(gpg::Vector3);                                         // 0xb35fb0
    void SetPosition(gpg::Vector3,bool preservePrevious);                      // 0xb35ed0
    void SetFacing(SCoordsVec2);                                              // 0xb35fe0
    void StoreDirection(SCoordsVec2);                                         // 0xb36080
    void StoreHeading(float);                                                 // 0xb360b0
    void SetHeading(float);                                                   // 0xb36030
};
} // namespace Moho
