#include "frustum.h"
#include "../frustum_fixture.h"

namespace planes {
using namespace planes32;
void Test(const Case& t) {
    Pose pose{},copy{};
    Ray ray{};
    gpg::Vector3 point{};
    gpg::Segment segment{};
    gpg::Matrix4 matrix{};
    gpg::Vector4 vector{};
    gpg::Plane plane{};
    Call(0x48fbb0,{0,P(copy.q)},{P(t.q)});
    Print(copy.q);
    Call(0x490190,{0,P(t.q),P(&t.segment.a)},{P(&pose)});
    Print(pose);
    Call(0x48fad0,{0,P(&copy)},{P(&pose)});
    Print(copy);
    Call(0x48fbd0,{P(&copy),P(&pose)});
    Print(copy);
    Call(0x48fb10,{P(&pose),0,0,0,0,P(&copy)});
    Print(copy);
    Call(0x51fd20,{0,P(pose.q),P(&pose.position)},{P(&matrix)});
    Print(matrix);
    Call(0x48f8b0,{P(&t.segment.b),0,0,0,P(&ray),P(&t.segment.a)});
    Print(ray);
    Call(0x48f630,{0,P(&vector)},{P(&t.vector)});
    Print(vector);
    Call(0x48d790,{0,0,0,0,P(&plane),P(&t.vector)});
    Print(plane);
    Call(0x5207d0,{P(&point),P(&t.matrix)},{P(&t.segment.a)});
    Print(point);
    Call(0x521140,{0,P(&t.segment),P(&t.matrix)},{P(&segment)});
    Print(segment);
    std::puts("");
    Fast<gpg::Vector4> v{};
    Call(0x490020,{P(&v)});
    unsigned i=0;
    for (unsigned address:{0x48ffb0,0x48ffe0,0x490050,0x490080,0x4900b0}) {
        v.resize(10,t.equations[i++]);
        Call(address,{0,0,0,0,P(&v)});
        Trace(v);
        Call(address,{0,0,0,0,P(&v)});
        Trace(v);
    }
    Exercise<Frustum>(t);
}
} // namespace planes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return planes::Run(argc,argv);
}
