#include "drawbounds_fixture.h"
#include "../src/moho/DrawBounds.h"

namespace bounds {
using namespace Moho::draw;
void Test(const Input& t) {
    Print(U(Overlaps(t.box,t.sphere)));
    Print(float(Power(t.base,t.exponent)));
    Print(LengthSquared(t.position));
    Print(Broadcast(t.sphere.radius));
    Print(PositiveMask(t.mask[0],t.mask[1],t.mask[2]));
    Print(EmptyBox());
    Print(InvalidSphere());
    Pose pose{{t.rotation[0],t.rotation[1],t.rotation[2],t.rotation[3]},t.position};
    Print(RotationAxes(pose.rotation));
    auto box=TransformBox(t.box,pose);
    Print(box);
    auto frustum=BoxFrustum(box);
    auto dump=[](const auto& group) {
        if (group.size()!=6) std::abort();
        for (unsigned i=0;i<6;++i) Print(group[i]);
    };
    dump(frustum.planes);
    dump(frustum.equations);
    dump(frustum.negative);
    dump(frustum.positive);
}
} // namespace bounds
int main(int argc,char** argv) { return bounds::Run(argc,argv); }
