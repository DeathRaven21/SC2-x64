#include "../src/moho/SimPrecision.h"
#include "contact_fixture.h"
#include "../src/moho/NavigationContact.h"

namespace contact {
using namespace Moho;
SCoordsVec2 V(Vec a) { return {a.x,a.z}; }
void Report(SCoordsVec2 v) { Float(v.x);Float(v.z); }
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    std::shared_ptr<NavigationGroup> groups[2];
    Agent agents[2];
    void Init(U i,const Item& x) {
        auto& a=agents[i];
        a.mAgentId=x.id;a.mPosition={x.pos.x,0,x.pos.z};
        a.mCollisionMask=x.mask;
        a.mRadius=x.radius;a.mPadding=x.padding;
        a.mPriority=x.priority;a.mUnknown05=x.mode;
        a.mFlags=x.flags&1;a.mFlagsD8=x.forced;
        a.mMotionFlags=(x.flags>>1)&1;
        a.mUnknown28=x.state;
        a.mCell={x.current.x,x.current.z};
        a.mPreviousCell={x.previous.x,x.previous.z};
        a.mDirection=V(x.dir);a.mFacingX=x.facing.x;a.mFacingZ=x.facing.z;
        a.mCurrentHeading=x.angle;
        a.mGoalCell={std::int16_t(x.goalCell),0};
        a.mUnknownF0=3;a.mUnknownF2=2;
        a.mPush=V(x.push);a.mCorrection=V(x.correction);
        auto& s=a.mSteering;
        s.mUnknownE8=V(x.avoid);s.mGoal=V(x.goal);s.mDistanceSquared=x.dist;
        s.mSpeed=2;s.mVelocity={3,4};s.mBrake=float(x.brake);
        s.mFlags21=(x.flags>>2)&1;s.mFlags80=(x.flags>>3)&1;
        if (x.group) {
            auto g=groups[x.group-1];a.mGroup=g;
            s.mGroupIndex=i;
            auto& slot=g->mState.mSlots[i];
            slot.mGoal=V(x.slotPos);slot.mFlags35=x.slot;
        }
    }
    void Test(const Trial& t) {
        for (U j=0;j<2;++j) {
            auto& g=groups[j];
            g=std::make_shared<NavigationGroup>();
            g->mState.mSlots.resize(2);
            g->mState.mHeading=.25f*float(j+1);
            g->mPlacementFlags=(t.formation>>j)&1;
        }
        Init(0,t.a);Init(1,t.b);
        ResolveContact(agents[0],agents[1]);
        for (auto& a:agents) {
            Out(a.mUnknown28);Float(a.mHeading);
            Report(a.mDirection);Float(a.mFacingX);Float(a.mFacingZ);
            Float(a.mSteering.mSpeed);Report(a.mSteering.mVelocity);
            Report(a.mPush);Report(a.mCorrection);Report(a.mSteering.mUnknownE8);
            Out(a.mUnknownF0);Out(a.mUnknownF2);
        }
    }
};
} // namespace contact
int main(int argc,char** argv) {
    if (contact::Run<contact::Native>(argc,argv)) return 1;
    Moho::SimPrecision precision;
    return contact::Run<contact::Native>(argc,argv);
}
