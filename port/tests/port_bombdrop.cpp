#include "../src/moho/PhysConstants.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "bombdrop_fixture.h"

namespace bombdrop {
struct Native {
    Moho::Sim sim;
    Moho::Unit unit{&sim};
    Moho::CUnitMotion motion{unit};
    void Check(Vec start,Vec velocity,Vec end,Vec gravity) {
        sim.mPhysConstants->mGravity=gravity;
        Print(sim.mPhysConstants->BombDropPoint(start,velocity,end));
        unit.mUnitMotion=&motion;
        motion.mVelocity=velocity;
        unit.mVariable.mTransform28.position=start;
        Print(Moho::BombDropPoint(unit,end));
    }
};
} // namespace bombdrop
int main(int argc,char** argv) { return bombdrop::Cases<bombdrop::Native>(argc,argv); }
