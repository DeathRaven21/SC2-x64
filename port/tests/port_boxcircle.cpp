#include "boxcircle_fixture.h"
#include "../src/moho/BoxCircle.h"

namespace primitives {
using namespace Moho::draw;
void Test(const Box2f& box,const Circle2f& circle,Point2 v0,Point2 v1,float time,unsigned index) {
    Print(v0.Dot(v1));
    const auto& point=circle.center;
    DistVector2Box2 q(point,box);
    Check(&q.GetVector()==&point && &q.GetBox()==&box);
    Check(!q.HasMultipleClosestPoints0() && !q.HasMultipleClosestPoints1());
    Print(q.MaxIterations);
    Print(q.ZeroThreshold);
    Print(double(q.GetContactTime()));
    Print(double(q.GetDifferenceStep()));
    Print(double(q.GetSquared()));
    Print(q.Get());
    q.SetDifferenceStep(time*.0025f);
    Print(double(q.GetDifferenceStep()));
    Print(float(.5/q.GetDifferenceStep()));
    Print(double(q.Get(time,v0,v1)));
    Print(double(q.GetSquared(time,v0,v1)));
    Print(double(q.GetDerivative(time,v0,v1)));
    Print(double(q.GetDerivativeSquared(time,v0,v1)));
    if (index%7==0) q.MaxIterations=index%13;
    Print(double(q.Get(-.5f,2.5f,v0,v1)));
    Print(double(q.GetContactTime()));
    Print(double(q.GetSquared(-.5f,2.5f,v0,v1)));
    Print(double(q.GetContactTime()));
    const auto a=q.GetClosestPoint0(),b=q.GetClosestPoint1();
    Print(a.x); Print(a.y); Print(b.x); Print(b.y);
    IntrBox2Circle2 hit(box,circle);
    Check(&hit.GetBox()==&box && &hit.GetCircle()==&circle);
    Print(unsigned(hit.Test()));
    Print(double(hit.GetContactTime()));
    Print(unsigned(hit.GetIntersectionType()));
    for (auto flip:{false,true}) {
        const bool found=hit.Find(time,flip ? v0 : v1,flip ? v1 : v0);
        Print(unsigned(found)); Print(hit.GetContactTime()); Print(unsigned(hit.GetIntersectionType()));
        if (found) { Print(hit.GetContactPoint().x); Print(hit.GetContactPoint().y); }
    }
    Intersector2f base;
    Check(!base.Test(time,v0,v1) && !base.Find(time,v0,v1) && !base.Test() && !base.Find());
}
} // namespace primitives

int main(int argc,char** argv) {
    using namespace primitives;
    return Planar<Box2f,Circle2f,Point2>(argc,argv,Test);
}
