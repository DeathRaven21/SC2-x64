#include "physbody_fixture.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"

namespace physbody {
using namespace Moho;
struct Native {
    void operator()(const Trial& t) {
        PhysBodyParameters p;
        VTransform pose;
        std::memcpy(&p,t.params,sizeof(t.params));std::memcpy(&pose,t.pose,sizeof(t.pose));
        SPhysConstants constants;
        SPhysBody body(&constants,p);
        std::printf(" %d",body.mConstants==&constants);
        Dump(&body.mMass,1);Dump(&body.mFallingMass,1);Dump(&body.mVolume,1);Dump(&body.mDragArea,1);
        Dump(&body.mInverseInertia,3);Dump(&body.mOffset,3);Dump(&body.mPosition,3);
        Dump(&body.mRotation,4);Dump(&body.mVelocity,3);Dump(&body.mAngularMomentum,3);
        body.SetTransform(pose);
        Dump(&body.mPosition,3);Dump(&body.mRotation,4);
        auto recovered=body.GetTransform();
        Dump(&recovered,7);
        std::memcpy(&body.mAngularMomentum,t.angular,12);
        auto w=body.AngularVelocity();Dump(&w,3);
        Unit unit;
        CUnitMotion motion(unit);
        if (t.body) unit.mBody=std::make_unique<SPhysBody>(body);
        unit.mUnitMotion=t.motion?&motion:nullptr;
        unit.mVariable.mTransform28.position=pose.position;
        std::memcpy(&unit.mVariable.mTransform44.position,t.previous,12);
        std::memcpy(&motion.mVelocity,t.velocity,12);
        unit.mVariable.mUnknown60=t.scale;
        unit.mVariable.mLayer=t.air?LAYER_Air:LAYER_Land;
        unit.mUnitVariable.mMovement=t.jump?RULEUMT_Jump:RULEUMT_None;
        auto projected=PredictPosition(t.valid ? &unit:nullptr,t.span);
        Dump(&projected,3);
    }
};
} // namespace physbody
int main(int argc,char** argv) { return physbody::Run<physbody::Native>(argc,argv); }
