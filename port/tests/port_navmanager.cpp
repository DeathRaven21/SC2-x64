#include "navmanager_fixture.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/Unit.h"

namespace navmanager {
using namespace Moho;
struct Native {
    NavigationManager manager;
    NavigationAgent* agents[count]{};
    std::weak_ptr<NavigationGroup> handles[groups];
    bool Exists(U i) { return agents[i]; }
    void Create(const Step& q) {
        auto& a=manager.CreateAgent({q.x,q.z},{q.dir[0],q.dir[1]});
        agents[q.unit]=&a;
        Out(a.mAgentId);Out(a.mUnknown28);Out(a.mPositionFlags&3);
        Out(Bits(a.mPosition.x));Out(Bits(a.mPosition.z));
        Out(Pack({a.mCell.x,a.mCell.z}));Out(Pack({a.mPreviousCell.x,a.mPreviousCell.z}));
        Out(Bits(a.mDirection.x));Out(Bits(a.mDirection.z));Out(Bits(a.mHeading));
        Out(Bits(a.mRadius));Out(a.mPriority);Out(a.mUnknown05&3);
        auto& s=a.mSteering;
        Out(Bits(s.mUnknown08));Out(Bits(s.mUnknown0C));Out(Bits(s.mMaxSpeed));
        Out(Bits(s.mAccel));Out(Bits(s.mBrake));Out(Bits(s.mUnknown1C));
        Out(Bits(s.mUnknown20));Out(Bits(s.mTurnRate));Out(s.mTurnFirst);
        Out(Bits(s.mUnknown2C));Out(Bits(a.mPadding));Out(s.mCostIncrement);
        Out(Bits(s.mGoal.x));Out(Bits(s.mGoal.z));Out(Bits(a.mUnknown6C));
        Out(Bits(s.mDistanceSquared));Out(Bits(a.mUnknownA4));Out(a.mFlagsD8&3);
        s.mCostIncrement=q.amount;
        a.mRadius=float(q.amount)*.03125f;
    }
    void Remove(U i) { Check(manager.RemoveAgent(agents[i]));agents[i]=nullptr; }
    void Clear() {
        manager.ClearAgents();
        for (auto& a:agents) a=nullptr;
    }
    void Drop(U i) {
        if (auto g=handles[i].lock()) Check(manager.RemoveGroup(g->mState.mId));
        Check(handles[i].expired());
    }
    void Layer(U i,U p) { manager.ChangeAgentLayer(*agents[i],p); }
    void Join(U i,U group) {
        auto& g=handles[group];
        if (g.expired()) g=manager.CreateGroup();
        agents[i]->JoinGroup(g);
    }
    void Handoff(U i,U group) {
        handles[group].lock()->mLeader=agents[i];
        Leave(i);
    }
    void Leave(U i) { manager.LeaveGroup(*agents[i]); }
    void Show(Step& q) {
        for (auto id:manager.AgentOrder()) {
            auto* a=manager.Agent(id);
            Out(id);Out(a->mSteering.mGroupIndex);
            Out(a->HasGroup()?a->mGroup.lock()->mState.mId:0);
        }
        Out(0);
        for (auto id:manager.GroupOrder()) Out(id);
        Out(0);
        for (auto& h:handles) {
            auto g=h.lock();
            if (!g) { Out(0);continue; }
            auto& s=g->mState;
            Out(s.mId);Out(g->mAgentCount);Out(g->mFlags&15);Out(s.mLimit);
            Out(Bits(g->mUnknown58));Out(Bits(s.mUnknown50));Out(s.mUnknown75);
            Out(g->mLeader?g->mLeader->mAgentId:0);
            Out(Pack({s.mGoalCell.x,s.mGoalCell.z}));Out(g->mPlacementFlags&3);
            Out(Bits(s.mUnknown40));Out(Bits(g->mHeading));Out(s.mUnknown76);
            for (auto j:s.mOrder) {
                auto& slot=s.mSlots[j];
                Out(j);Out(slot.mAgent->mAgentId);Out(slot.mSize);Out(slot.mFlags35&7);
                Out(Bits(slot.mGoal.x));Out(Bits(slot.mGoal.z));
            }
            Out(0);
        }
        manager.AddCosts({0,0,16,16},q.cost);
    }
};
// Native ownership can end in either order. A replaced agent must not
// clear the unit's new registration when the old slot is eventually freed.
void CheckLifetimes() {
    Unit unit;
    {
        NavigationManager manager;
        auto create=[&](Unit& u) {
            return u.mNavigationAgent=&manager.CreateAgent({4,5},{1,0},&u);
        };
        auto* first=create(unit);
        auto* next=create(unit);
        Check(manager.RemoveAgent(first) && unit.mNavigationAgent==next);
        Check(manager.RemoveAgent(next) && !unit.mNavigationAgent);
        create(unit);
        manager.ClearAgents();
        Check(!unit.mNavigationAgent);
        {
            Unit temporary;
            create(temporary);
        }
        manager.ClearAgents();
        create(unit);
    }
    Check(!unit.mNavigationAgent);
}
} // namespace navmanager
int main(int argc,char** argv) {
    navmanager::CheckLifetimes();
    return navmanager::Run<navmanager::Native>(argc,argv);
}
