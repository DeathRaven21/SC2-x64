#include "../src/moho/RotationMath.h"
namespace rotationmath {
using namespace Moho::draw;
using Q=Rotation;
using E=Moho::VEulers3;
}
#include "rotationmath_fixture.h"

namespace rotationmath {
void Test(const Input& t) {
    auto q=t.a;
    Print(Component(q,t.component));
    Print(Negate(q));
    Print(Dot(q,t.b));
    Print(Length(q));
    Print(unsigned(Equal(q,t.b)));
    Normalize(q);
    Print(q);
    Print(ToRotation(t.axes));
    Print(RotationZ(t.angles.roll));
    Print(RotationX(t.angles.pitch));
    Print(RotationY(t.angles.yaw));
    Print(Multiply(t.a,t.b));
    Print(ToRotation(t.angles));
    auto m=AxesFromEuler(t.angles);
    Print(m);
    Print(ToEuler(m));
    Print(ToEuler(t.axes));
    Print(IdentityAxes());
    Print(unsigned(IsOrthonormal(m)));
    Print(unsigned(IsOrthonormal(t.axes)));
    auto a=t.axes;
    Orthonormalize(a);
    Print(a);
    Print(unsigned(IsOrthonormal(a)));
    BuildAxes(a,t.axes.row[2],t.axes.row[1]);
    Print(a);
    Print(unsigned(IsOrthonormal(a)));
    q=t.a;
    Print(unsigned(LimitAngle(q,t.step)));
    Print(q);
    bool done;
    Print(StepRotation(t.a,t.b,t.step,done));
    Print(unsigned(done));
    Print(float(Atan2(t.a.x,t.a.w)));
    Print(Slerp(t.a,t.b,t.t));
}
} // namespace rotationmath
int main(int argc,char** argv) { return rotationmath::Run(argc,argv); }
