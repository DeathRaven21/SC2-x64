#include "navgrid_driver.h"
#include <limits>

namespace navformation {
struct NativeStep : GridNative {
    explicit NativeStep(const GridCase& d) : GridNative(d) {
        if (d.routing&2) s.mCosts=nullptr;
        if (d.routing&4) s.mRoute.reset();
        if (d.routing&8) g.mLeader=&agents[0];
        g.mFlags|=1;
        g.mHeading=d.turn;
        s.mPreviousCell=g.mLeaderCell;s.mUnknown75=(d.marks>>10)&1;
        s.mUnknown44=d.marks&128 ? d.turn:std::numeric_limits<float>::max();
        s.mUnknown4D=1+(d.initial&1);
        s.mUnknown09=(d.marks>>4)&1;
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];
            if (d.marks&64) a.mGoalCell=s.mGoalCell;
            a.mSteering.mTurnRate=d.agents[i].radius;
            if (d.marks&32) a.mSteering.mFlags4D|=1;
            if (d.marks&256) a.mUnknown28=1;
        }
    }
    void Step(const GridCase& d,U) {
        if (d.routing&16) Out(TickFormation(g,d.elapsed));
        else Out(AdvanceFormation(g,d.elapsed));
    }
    void Snapshot(const GridCase& d) {
        Out(g.mLeader?g.mLeader->mAgentId:0);Out(g.mPlacementFlags);
        Out(!s.mRoute.expired());Out(bool(s.mCosts));Out(s.mLimit);Out(s.mUnknown4D);Out(s.mFlags60);
        Out(Bits(g.mLeaderPosition.x));Out(Bits(g.mLeaderPosition.z));
        Out(Pack({g.mLeaderCell.x,g.mLeaderCell.z}));Out(Pack({s.mPreviousCell.x,s.mPreviousCell.z}));
        Out(Bits(g.mForwardPoint.x));Out(Bits(g.mForwardPoint.z));Out(Bits(g.mForwardDistance));
        Out(Bits(s.mHeading));Out(Bits(g.mHeading));Out(Pack({s.mGoalCell.x,s.mGoalCell.z}));
        Out(Bits(s.mUnknown40));Out(Bits(s.mUnknown48));
        GridNative::Snapshot(d);
    }
};
} // namespace navformation
int main(int argc,char** argv) {
    return navformation::RunGrid<navformation::NativeStep>(argc,argv);
}
