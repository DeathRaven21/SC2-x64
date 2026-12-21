#include "../src/moho/AimMath.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "aimmath_fixture.h"

namespace aimmath {
using namespace Moho;
using namespace Moho::draw;
using Vec=gpg::Vector3;
using Mat=gpg::Matrix3;
void Test(U i,const Pose& pose,Vec target,Vec velocity,const Mat& m,
          float speed,float gravity,float pitch) {
    RProjectileBlueprintPhysics physics;
    for (int k=0;k<3;++k) {
        physics.mUseGravity=k==2;
        Print(LeadTarget(k ? &physics:nullptr,pose,speed,target,velocity));
    }
    SPhysConstants params;
    params.mGravity.y=gravity;
    float a=-9,b=9;
    Print(U(params.BallisticAngles(pose.position,target,speed,i%7 ? &a:nullptr,i%5 ? &b:nullptr)));
    Print(a); Print(b);
    for (float angle:{a,b,pitch}) Print(BallisticDirection(pose.position,target,angle));
    VEulers3 angles{};
    Print(U(AimAngles(m,angles)));
    Print(angles.roll); Print(angles.pitch); Print(angles.yaw);
    Print(Unrotate(pose.rotation,velocity));
    Print(AimHeading(Point2{velocity.x,velocity.y}));
    Print(AimHeading(pose.rotation));
}
} // namespace aimmath

int main(int argc,char** argv) {
    using namespace aimmath;
    return Run<Pose,Vec,Mat>(argc,argv,Test);
}
