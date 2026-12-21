#include "navlayout_fixture.h"
#include "../src/moho/NavigationLayout.h"

namespace navlayout {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    NavigationGroup group;
    Agent agents[capacity];
    void Rows(const Case& d) {
        auto& s=group.mState;
        group.mAgentCount=d.count;group.mFlags=d.flags;
        s.mUnknown50=d.gap;s.mSlots.resize(d.count+1);
        for (U i=1;i<=d.count;++i) {
            auto& slot=s.mSlots[i];slot.mSize=d.sizes[i-1];slot.mAgent=&agents[i-1];
            slot.mSlotId=i;slot.mFlags35=6;
            auto& a=agents[i-1];
            a.mAgentId=i;a.mPosition={d.x[i-1],0,d.z[i-1]};
            a.mDirection={d.dir[i-1],1};a.mRadius=slot.mSize*.5f;
            a.mSteering.mMaxSpeed=d.speed[i-1];
            s.mOrder.push_back(i);
        }
        BuildFormationRows(group);
        group.mLeaderPosition={d.leader[0],d.leader[1]};
        group.mForwardPoint={d.forward[0],d.forward[1]};
        group.mForwardDistance=d.travel;
        s.mHeading=d.angle;s.mFlags60=d.motion;
        PlaceDirectFormation(group);
        AssignFormationSlots(group);
        Out(s.mUnknown75);Out(s.mUnknown76);Out(s.mUnknown78);
        Out(group.mFlags);Out(s.mUnknown54);Out(Bits(group.mUnknown58));Out(Bits(s.mUnknown5C));
        for (auto i:s.mOrder) {
            auto& slot=s.mSlots[i];
            Out(slot.mAgent->mAgentId);Out(agents[i-1].mSteering.mGroupIndex);
            Out(agents[i-1].mSteering.mFormationRow);
            Out(Bits(slot.mGoal.x));Out(Bits(slot.mGoal.z));Out(Bits(slot.mPrevious.x));Out(Bits(slot.mPrevious.z));
            Out(Bits(slot.mUnknown2C));Out(slot.mFlags35);
            Out(slot.mUnknown09);Out(Bits(slot.mOffset.x));Out(Bits(slot.mOffset.z));
            Out(Bits(slot.mUnknown14.x));Out(Bits(slot.mUnknown14.z));
        }
    }
};
} // namespace navlayout
int main(int argc,char** argv) { return navlayout::Run<navlayout::Native>(argc,argv); }
