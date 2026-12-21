#include "primitive_fixture.h"
#include "../src/moho/PointBoxDistance.h"

namespace primitives {
using namespace Moho::draw;
void Test(const Sample<Box3f>& s,unsigned index) {
    const auto& box=s.box;
    const auto& point=s.sphere.center;
    auto v0=s.velocity0,v1=s.velocity1;
    Print(LoadBox(box.center,box.axis,box.extent));
    Print(unsigned(Contains(box,point)));
    Print(double(std::fabs(s.time)));
    DistVector3Box3 q(point,box);
    Check(&q.GetVector()==&point && &q.GetBox()==&box);
    Check(!q.HasMultipleClosestPoints0() && !q.HasMultipleClosestPoints1());
    Print(q.MaxIterations);
    Print(q.ZeroThreshold);
    Print(double(q.GetContactTime()));
    Print(double(q.GetDifferenceStep()));
    Print(double(q.GetSquared()));
    Print(q.Get());
    q.SetDifferenceStep(s.time*.0025f);
    Print(double(q.GetDifferenceStep()));
    Print(float(.5/q.GetDifferenceStep()));
    Print(double(q.Get(s.time,v0,v1)));
    Print(double(q.GetSquared(s.time,v0,v1)));
    Print(double(q.GetDerivative(s.time,v0,v1)));
    Print(double(q.GetDerivativeSquared(s.time,v0,v1)));
    if (index%7==0) q.MaxIterations=index%13;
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
