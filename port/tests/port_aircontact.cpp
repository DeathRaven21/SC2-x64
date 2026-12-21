#include "aircontact_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace aircontact {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    occupancy::Spatial terrain;
    Sim sim;
    RUnitBlueprint bp{"hull",&spec};
    Unit unit{&sim};
    CUnitMotion motion{unit};
    Native() {
        sim.mMap=&terrain.map;
        unit.mConstant.mBlueprint=&bp;
        unit.mSpatial=std::make_unique<EntitySpatialState>();
        unit.mBody=std::make_unique<SPhysBody>(sim.mPhysConstants.get(),PhysBodyParameters{});
    }
    void Test(const Sample& t) {
        terrain.Begin(t.map);
        bp.mAir.mFlyInWater=t.inWater;
        bp.mSizeX=2*t.extent.x;bp.mSizeZ=2*t.extent.z;
        bp.mPhysics.mGroundCollisionOffset=t.clearance;
        motion.mVerticalOffset=t.gap;
        auto& hull=unit.mSpatial->collision;
        if (t.shape==1) {
            draw::Box3f box{{},{{1,0,0},{0,1,0},{0,0,1}},t.extent};
            hull=std::make_unique<DColPrimBox>(box,t.local);
        } else if (t.shape==2) {
            hull=std::make_unique<DColPrimSphere>(gpg::Sphere{{},t.extent.x},t.local);
        } else hull.reset();
        auto& body=*unit.mBody;
        auto q=t.rotation;
        body.mMass=t.mass;body.mInverseInertia=t.inertia;
        body.mOffset=t.center;body.mPosition=t.position;
        body.mRotation={q.w,q.x,q.y,q.z};
        body.mVelocity={t.velocity.x,t.velocity.y,t.velocity.z};
        body.mAngularMomentum=t.spin;
        for (unsigned step=0;step<3;++step) {
            Show(motion.CheckGroundContact());
            Dump(body.mPosition);Dump(body.mVelocity);Dump(body.mAngularMomentum);
        }
    }
};
} // namespace aircontact

int main(int argc,char** argv) {
    return aircontact::Cases<aircontact::Native>(argc,argv);
}