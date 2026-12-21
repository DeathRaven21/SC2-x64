#include "primitive_fixture.h"
#include "../src/moho/PointSegmentDistance.h"

namespace primitives {
using namespace Moho::draw;
void Test(const Sample<Box3f>& s,unsigned index) {
    auto segment=Segment3f::Between(s.start,s.end);
    if (index%3==0) segment={s.box.center,s.box.axis[1],s.box.extent.y};
    const auto& point=s.sphere.center;
    auto v0=s.velocity0,v1=s.velocity1;
    DistVector3Segment3 q(point,segment);
    Check(&q.GetVector()==&point && &q.GetSegment()==&segment);
    Print(q.GetSquared());
    Print(q.Get());
    Print(double(q.Get(s.time,v0,v1)));
    Print(double(q.GetSquared(s.time,v0,v1)));
    Print(double(q.Get(-.5f,2.5f,v0,v1)));
    Print(double(q.GetContactTime()));
    Print(double(q.GetSquared(-.5f,2.5f,v0,v1)));
    Print(double(q.GetContactTime()));
    for (int i=0;i<3;++i) Print(q.GetClosestPoint0()[i]);
    for (int i=0;i<3;++i) Print(q.GetClosestPoint1()[i]);
}
} // namespace primitives

int main(int argc,char** argv) {
    return primitives::Run<Moho::draw::Box3f>(argc,argv,primitives::Test);
}
