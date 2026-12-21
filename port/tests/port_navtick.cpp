#include "navtick_fixture.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/NavigationSteer.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/NavigationGroupRoute.h"

namespace navtick {
using namespace Moho;
struct Native : Board {
    NavigationManager manager;
    NavigationAgent* units[count]{};
    PathGrid grid{side,side,{},bytes};
    void Clear(Frame& f) {
        manager.ClearAgents();
        Board::Clear(f);
    }
    void Add(U j,const Data& d) {
        auto& a=manager.CreateAgent({d.x,d.z},{d.dir[0],d.dir[1]});
        units[j]=&a;
        a.mCosts=&grid;
        a.mFlagsA0=d.flags&6;a.mFlags=d.flags>>4&1;
        a.mSteering.mFlags21=(d.flags>>5)%7==0;
        a.mSteering.mTurnFirst=(d.flags>>7)&1;
        a.mRadius=d.radius;a.mPadding=d.padding;
        a.mCollisionMask=d.mask;a.mUnknown05=d.mode;a.mPriority=d.priority;
        a.mUnknownA4=d.damping;
        manager.ChangeAgentLayer(a,d.plane);
        SetSteeringGoal(a,{d.goal[0],d.goal[1]});
    }
    void Group(bool active) {
        auto single=manager.CreateGroup(),group=manager.CreateGroup();
        units[0]->JoinGroup(single);
        units[1]->JoinGroup(group);units[2]->JoinGroup(group);
        if (active) {
            auto formation=manager.CreateGroup();
            for (U j=3;j<count;++j) units[j]->JoinGroup(formation);
            ActivateGroupRoute(*formation.lock());
        }
    }
    void Step(const Frame& f) {
        auto& a=*units[f.subject];
        if (f.phase%7==2) SetSteeringGoal(a,{f.target[0],f.target[1]});
        if (f.phase%13==3) manager.ChangeAgentLayer(a,f.plane);
        if (f.phase%11==5) manager.Unregister(a);
        if (f.phase%9==7) {
            a.mCorrection={f.amount[0],f.amount[1]};
            if (!(a.mFlagsA0&2)) a.mUnknownA4=.875f;
        }
        manager.Tick(f.dt);
        if (auto g=units[3]->mGroup.lock()) {
            auto& s=g->mState;
            Out(g->mLeader?g->mLeader->mAgentId:0);Out(g->mFlags&31);Out(g->mPlacementFlags&3);
            Put(g->mLeaderPosition.x);Put(g->mLeaderPosition.z);
            Put(g->mHeading);Put(s.mHeading);Out(s.mUnknown76);Out(s.mUnknown78);
            for (auto i:s.mOrder) {
                auto& slot=s.mSlots[i];
                Out(slot.mAgent->mAgentId);Out(slot.mAgent->mSteering.mGroupIndex);
                Out(slot.mSlotId);Out(slot.mFlags35&7);Put(slot.mGoal.x);Put(slot.mGoal.z);
            }
        }
    }
    void Report(U j) {
        auto& a=*units[j];
        Put(a.mPosition.x);Put(a.mPosition.z);
        Out(Pack({a.mCell.x,a.mCell.z}));Out(Pack({a.mPreviousCell.x,a.mPreviousCell.z}));
        Out(a.mPositionFlags&3);Out(a.mUnknown28);
        Put(a.mDirection.x);Put(a.mDirection.z);Put(a.mCurrentHeading);Put(a.mHeading);
        Put(a.mSteering.mSpeed);Put(a.mFacingX);Put(a.mFacingZ);
        Put(a.mDisplacement.x);Put(a.mDisplacement.z);Put(a.mCorrection.x);Put(a.mCorrection.z);
        Put(a.mPush.x);Put(a.mPush.z);Put(a.mSteering.mUnknownE8.x);Put(a.mSteering.mUnknownE8.z);
        Out(a.mBucketId);Out(a.mUnknownF0);Out(a.mUnknownF2);
        Out(a.mUnknownA9);Out(a.HasGroup());
    }
};
} // namespace navtick
int main(int argc,char** argv) { return navtick::Run<navtick::Native>(argc,argv); }
