#include "NavigationManager.h"
#include "NavigationConsole.h"
#include "NavigationGoal.h"
#include "NavigationGroupRoute.h"
#include "NavigationSteer.h"
#include "ScopedWeakPtr.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
using Group=NavigationGroup;

// The first slot is the list sentinel. Recycling an index does not change
// insertion order: a new agent always goes at the tail of the active list.
template<class T>
unsigned Insert(std::vector<T>& slots,std::deque<unsigned>& freed,
                std::vector<unsigned>& order,T item) {
    unsigned id=unsigned(slots.size());
    if (freed.empty()) slots.push_back(std::move(item));
    else {
        id=freed.front();freed.pop_front();
        slots[id]=std::move(item);
    }
    order.push_back(id);
    return id;
}

void Retire(std::vector<unsigned>& order,std::deque<unsigned>& freed,unsigned id) {
    auto p=std::find(order.begin(),order.end(),id);
    if (p!=order.end()) {
        order.erase(p);
        freed.push_back(id);
    }
}

class ManagedAgent final : public NavigationAgent {
public:
    ManagedAgent(NavigationManager& world,Unit* unit):owner(world),mUnit(unit) {
        mRadius=1;
        mUnknown05=1;
        mPadding=1.5f;
        auto& s=mSteering;
        s.mUnknown08=3;s.mUnknown0C=1;
        s.mMaxSpeed=3;s.mAccel=s.mBrake=10;
        s.mUnknown1C=1.5f;s.mUnknown20=1;
        s.mTurnRate=1.5f;s.mTurnFirst=true;s.mUnknown2C=1;
        s.mCostIncrement=2;
        mPositionFlags=2;
        mCell=mPreviousCell=mGoalCell={-1,-1};
        mUnknown28=6;mDirection={1,0};
        mUnknown56=16;mFacingZ=1;
        s.mGoal={-1,-1};
        mUnknown6C=.5f;s.mDistanceSquared=100;
        mCollisionMask=~0u;
        mUnknownA4=.5f;
        mFlagsD8=1;mUnknownDC=1;
    }
    NavigationDebugCommands* debugOwner=nullptr;
    ~ManagedAgent() override {
        // 0xb419bb clears +0x60 before a released slot can be recycled.
        if (debugOwner && debugOwner->manager==&owner && debugOwner->debugAgent==mAgentId)
            debugOwner->debugAgent=0;
        // Session teardown can free agents before a retired unit reaches
        // deferred deletion. Preserve a replacement agent if one was assigned.
        if (auto* unit=mUnit.Get(); unit && unit->mNavigationAgent==this)
            unit->mNavigationAgent=nullptr;
    }
    void Init(SCoordsVec2 p,SCoordsVec2 dir) {
        if (p.x<0) p.x=0;
        if (p.z<0) p.z=0;
        mPreviousCell=TruncatedCell({p.x,0,p.z});
        StorePosition({p.x,mPosition.y,p.z});
        SetFacing(dir);
        mUnknownF0=0;
    }
    void JoinGroup(const std::weak_ptr<Group>& requested) override {
        auto group=requested.lock();
        if (group==mGroup.lock()) return;
        owner.LeaveGroup(*this);
        mMotionFlags&=~1u;
        if (!group) return;
        mGroup=group;
        auto& data=group->mState;
        NavigationGroupSlot member;
        member.mAgent=this;
        member.mGoal=member.mPrevious={gpg::LoadX87(mPosition.x),gpg::LoadX87(mPosition.z)};
        member.mFlags35=4;
        member.mSize=group->SlotWidth(mRadius);
        mSteering.mGroupIndex=Insert(data.mSlots,data.mFree,data.mOrder,member);
        data.mSlots[mSteering.mGroupIndex].mSlotId=mSteering.mGroupIndex;
        group->mAgentCount=unsigned(data.mOrder.size());
        group->mFlags|=8;
    }
private:
    NavigationManager& owner;
    ScopedWeakPtr<Unit> mUnit;
};
} // namespace

NavigationManager::NavigationManager():mAgents(1),mGroups(1) {}

NavigationManager::~NavigationManager() {
    ClearAgents();
    while (!mGroupOrder.empty()) RemoveGroup(mGroupOrder.front());
}

NavigationAgent& NavigationManager::CreateAgent(SCoordsVec2 p,SCoordsVec2 direction) {
    return CreateAgent(p,direction,nullptr);
}

NavigationAgent& NavigationManager::CreateAgent(SCoordsVec2 p,SCoordsVec2 direction,Unit* unit) {
    auto agent=std::make_unique<ManagedAgent>(*this,unit);
    auto& result=*agent;
    result.mAgentId=Insert(mAgents,mFreeAgents,mAgentOrder,
                           std::unique_ptr<NavigationAgent>(std::move(agent)));
    result.Init(p,direction);
    return result;
}

NavigationAgent* NavigationManager::Agent(unsigned id) const {
    return id<mAgents.size() ? mAgents[id].get():nullptr;
}

void NavigationManager::SelectDebugAgent(NavigationDebugCommands& console,NavigationAgent* next) {
    if (auto* old=Agent(console.debugAgent)) {
        old->mDebugFlags&=~1u;
        static_cast<ManagedAgent*>(old)->debugOwner=nullptr;
    }
    console.debugAgent=0;
    if (next && Agent(next->mAgentId)==next) {
        next->mDebugFlags|=1;
        static_cast<ManagedAgent*>(next)->debugOwner=&console;
        console.debugAgent=next->mAgentId;
    }
}

bool NavigationManager::RemoveAgent(NavigationAgent* a) {
    if (!a || Agent(a->mAgentId)!=a) return false;
    auto id=a->mAgentId;
    Retire(mAgentOrder,mFreeAgents,id);
    if (a->mIndex) a->mIndex->Detach(*a);
    StopNavigationAgent(*a,false,true);
    LeaveGroup(*a);
    mAgents[id].reset();
    return true;
}

void NavigationManager::ClearAgents() {
    while (!mAgentOrder.empty()) RemoveAgent(Agent(mAgentOrder.front()));
    mAgents.resize(1);mFreeAgents.clear();
}

// The original keeps one pair of formation settings for its active manager.
// Store overrides on the reserved group sentinel so parallel simulations
// do not share changes made by a console command.
NavigationGroup& NavigationManager::SlotDefaults() {
    if (!mGroups[0]) mGroups[0]=std::make_shared<NavigationGroup>();
    return *mGroups[0];
}

float NavigationManager::SlotCushion() const {
    return mGroups[0] ? mGroups[0]->mState.mUnknown50 : 1.5f;
}

float NavigationManager::SlotGridSize() const {
    return mGroups[0] ? mGroups[0]->mSlotGridSize : 1.f;
}

void NavigationManager::SetSlotCushion(float value) {
    SlotDefaults().mState.mUnknown50=value;
    for (unsigned id:mGroupOrder) {
        mGroups[id]->mState.mUnknown50=value;
        mGroups[id]->mFlags|=8;
    }
}

void NavigationManager::SetSlotGridSize(float value) {
    SlotDefaults().mSlotGridSize=value;
    for (unsigned id:mGroupOrder) {
        // The slot's stored width is assigned once, on joining the group.
        mGroups[id]->mSlotGridSize=value;
        mGroups[id]->mFlags|=8;
    }
}

std::weak_ptr<NavigationGroup> NavigationManager::CreateGroup() {
    auto g=std::make_shared<NavigationGroup>();
    auto& state=g->mState;
    state.mUnknown50=SlotCushion();
    g->mSlotGridSize=SlotGridSize();
    state.mId=Insert(mGroups,mFreeGroups,mGroupOrder,g);
    g->mFlags=10;
    g->mLeaderCell=state.mPreviousCell={-1,-1};
    state.mLimit=21;
    state.mUnknown44=state.mUnknown48=std::numeric_limits<float>::max();
    state.mUnknown75=1;
    state.mSlots.resize(1);
    g->mUnknown58=10;
    return g;
}

bool NavigationManager::RemoveGroup(unsigned id) {
    if (!id) return false;
    if (id>=mGroups.size() || !mGroups[id]) return true;
    auto& group=*mGroups[id];
    auto& state=group.mState;
    ClearGroupRoute(group);
    while (!state.mOrder.empty()) {
        auto pos=state.mOrder.front();
        auto* a=state.mSlots[pos].mAgent;
        if (a && a->mGroup.lock().get()==&group) LeaveGroup(*a);
        else Retire(state.mOrder,state.mFree,pos);
    }
    state.mSlots.resize(1);state.mFree.clear();
    group.mAgentCount=0;
    mGroups[id].reset();
    Retire(mGroupOrder,mFreeGroups,id);
    return true;
}

void NavigationManager::LeaveGroup(NavigationAgent& a) {
    auto group=a.mGroup.lock();
    if (!group) return;
    auto& state=group->mState;
    if (a.mRoutes[1] && a.mRoutes[1]==state.mRoute.lock()) ClearNavigationRoutes(a);
    unsigned index=a.mSteering.mGroupIndex;
    if (index<state.mSlots.size() && state.mSlots[index].mAgent==&a) {
        state.mSlots[index].mAgent=nullptr;
        Retire(state.mOrder,state.mFree,index);
        group->mAgentCount=unsigned(state.mOrder.size());
    }
    if (group->mLeader==&a) {
        if (state.mOrder.empty()) ClearGroupRoute(*group);
        else {
            group->mLeader=state.mSlots[state.mOrder.front()].mAgent;
            SetGroupRoute(*group,group->mLeader->ActiveRoute());
        }
    }
    group->mFlags|=8;
    a.mGroup.reset();
    a.mSteering.mGroupIndex=0;
}

void NavigationManager::AddCosts(gpg::Rect2i grid,std::uint8_t* costs) const {
    if (!costs) return;
    for (auto id:mAgentOrder) {
        auto& agent=*mAgents[id];
        auto p=agent.mPreviousCell;
        if (p.x<grid.x0 || p.z<grid.y0 || p.x>=grid.x1 || p.z>=grid.y1) continue;
        auto& value=costs[std::size_t(p.z-grid.y0)*(grid.x1-grid.x0)+(p.x-grid.x0)];
        if (value<200) value=std::uint8_t(std::min(253,value+agent.mSteering.mCostIncrement));
    }
}
} // namespace Moho
