#include "frustum_fixture.h"
#include "../src/moho/Frustum.h"

namespace planes {
using namespace Moho::draw;
void Test(const Case& t) {
    Rotation q{t.q[0],t.q[1],t.q[2],t.q[3]};
    Print(Rotation::Load(q));
    auto pose=Pose::Load(q,t.segment.a);
    Print(pose);
    Print(Pose::Load(pose));
    Print(Pose::Load(pose));
    Print(pose.Inverse());
    Print(pose.ToMatrix());
    Print(Ray::Between(t.segment.a,t.segment.b));
    Print(LoadVector(t.vector));
    Print(NormalizePlane(t.vector));
    Print(ProjectPoint(t.matrix,t.segment.a));
    Print(ProjectSegment(t.matrix,t.segment));
    std::puts("");
    gpg::fastvector_n<gpg::Vector4,6> v;
    for (int i=0;i<5;++i) {
        v.resize(10,t.equations[i]);
        v.ResetStorage();
        Trace(v);
        v.ResetStorage();
        Trace(v);
    }
    Exercise<Frustum>(t);
}
} // namespace planes
int main(int argc,char** argv) { return planes::Run(argc,argv); }
