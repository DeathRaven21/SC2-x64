#include "boxcircle_fixture.h"
#include "../src/moho/RayBox2.h"

namespace primitives {
using namespace Moho::draw;
void Test(const Box2f& b,const Circle2f& c,Point2 v,Point2 w,float time,unsigned index) {
    auto box=MakeBox2(b.center,b.axis[0],b.axis[1],b.extent[0],b.extent[1]);
    Print(box);
    Ray2f ray{c.center,index%11==0?Point2{}:v};
    Print(Perpendicular(w));
    IntrRay2Box2 hit(ray,box);
    Check(&hit.GetRay()==&ray && &hit.GetBox()==&box);
    Print(unsigned(hit.Test()));
    Print(unsigned(hit.Find()));
    Print(hit.GetQuantity());
    Print(unsigned(hit.GetIntersectionType()));
    for (int i=0;i<hit.GetQuantity();++i) { Print(hit.GetPoint(i).x);Print(hit.GetPoint(i).y); }
    float start=-c.radius,end=std::fabs(time);
    int count=0;
    auto type=Intersector2f::Empty;
    Point2 points[2]{};
    Print(unsigned(IntrRay2Box2::DoClipping(start,end,ray,box,index%2,count,points,type)));
    Print(count); Print(unsigned(type)); Print(points);
    Print(unsigned(IntrRay2Box2::Clip(v.x,w.y,start,end)));
    Print(start); Print(end);
}
} // namespace primitives
int main(int argc,char** argv) {
    using namespace primitives;
    return Planar<Box2f,Circle2f,Point2>(argc,argv,Test);
}
