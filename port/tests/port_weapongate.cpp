#include "../src/moho/UnitWeapon.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weapongate_fixture.h"

namespace weapongate {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    STIMap map{4,4};
    Sim sim;
    RUnitBlueprint body{"unit",&spec};
    RWeaponBlueprint bp{"weapon",&spec};
    Unit unit{&sim};
    CUnitMotion motion{unit};
    UnitWeapon w;
    Native() {
        sim.mMap=&map;
        unit.mConstant.mBlueprint=&body;
        unit.mUnitMotion=&motion;
        w.mUnit=&unit;w.mBlueprint=&bp;
    }
    void Test(const Sample& d) {
        map.SetWater(d.wet,d.water);
        body.mAI.mAttacker.mNeedUnpack=d.unpack;
        body.mAir.mCanFly=d.fly;body.mAir.mWinged=d.winged;
        body.mAir.mMaxAirspeed=d.speedLimit;
        body.mPhysics.mAttackElevation=d.elevation;
        bp.mWeaponUnpacks=d.animation;
        bp.mWeaponUnpackLocksMotion=d.locks;
        bp.mAboveWaterFireOnly=d.above;bp.mBelowWaterFireOnly=d.below;
        bp.mAutoInitiateAttackCommand=d.automatic;bp.mNeedToComputeBombDrop=d.bomb;
        bp.mMaxRadius=d.maxRange;bp.mMinRadius=d.minRange;
        w.mAimReady=d.ready;w.mAimBone=d.bone;
        unit.mVariable.mLayer=ELayer(d.layer);
        unit.mUnitVariable.mUnknown04[2]=int(d.blocked);
        unit.mUnitVariable.mUnknown20=d.flags;
        unit.GetAttributes().mValues[2]=d.multiplier;
        unit.mVariable.mTransform28={{d.q[0],d.q[1],d.q[2],d.q[3]},d.location};
        unit.mVariable.mTransform44.position=d.previous;
        unit.mVariable.mUnknown60=1;
        unit.mPendingCoords={{d.pending[0],d.pending[1],d.pending[2],d.pending[3]},d.location};
        motion.mVerticalOffset=d.offset;motion.mVelocity=d.velocity;
        Print(w.AimForward());
        CAiTarget t;
        Print(unsigned(w.CanFireAt(t)));
        t.mType=STITARGET_Position;t.mPosition=d.target;
        Print(unsigned(w.CanFireAt(t)));
    }
};
} // namespace weapongate
int main(int argc,char** argv) { return weapongate::Cases<weapongate::Native>(argc,argv); }
