#include "navslotfit_fixture.h"
#include "../src/moho/NavigationLayout.h"
#include "../src/moho/PathSearch.h"
#include "../src/moho/RotationMath.h"

namespace navslotfit {
using namespace Moho;
void PointOut(SCoordsVec2 v) { Out(Bits(v.x));Out(Bits(v.z)); }
struct Native {
    NavigationGroup group;
    PathGrid costs;
    explicit Native(const Trial& d) : costs{width,height,{},d.cost} {
        auto& s=group.mState;
        if (d.grid) s.mCosts=&costs;
        group.mLeaderPosition={d.p.x+.25f,d.p.z+.5f};group.mLeaderCell={d.p.x,d.p.z};
        s.mLimit=d.limit;s.mHeading=d.heading;s.mUnknown50=d.gap;
        s.mUnknown54=d.rows;group.mUnknown58=d.span;s.mUnknown68=d.shift;
        s.mSlotMin={d.a.x,d.a.z};s.mSlotMax={d.b.x,d.b.z};
        s.mSlots.resize(d.n+1);
        for (U j=1;j<=d.n;++j) {
            s.mOrder.push_back(j);
            auto& p=s.mSlots[j];
            p.mOffset={d.offsets[j-1][0],d.offsets[j-1][1]};
            p.mUnknown14={13,17};p.mFlags35=B(d.seed+j);
        }
    }
    void Check(const Trial& d) {
        auto& s=group.mState;
        for (U i:s.mOrder) {
            auto& slot=s.mSlots[i];
            auto v=RotateFormationOffset(slot.mOffset,d.heading);
            PointOut(v);
            Out(Bits(float(draw::Atan2(v.x,v.z))));
            auto p=RotateFormationPoint({v.x,v.z,17},{d.shift,d.gap},d.heading);
            Out(Bits(p.x));Out(Bits(p.y));Out(Bits(p.z));
            Out(TestFormationSlot(group,slot));PointOut(slot.mGoal);
        }
    }
    void Place(bool force) {
        auto& s=group.mState;
        Out(RepackFormationSlots(group,force));
        Out(Pack({s.mSlotMin.x,s.mSlotMin.z}));Out(Pack({s.mSlotMax.x,s.mSlotMax.z}));
        for (U i:s.mOrder) {
            auto& p=s.mSlots[i];
            PointOut(p.mUnknown14);PointOut(p.mGoal);Out(p.mFlags35);
        }
    }
};
} // namespace navslotfit
int main(int argc,char** argv) { return navslotfit::Run<navslotfit::Native>(argc,argv); }
