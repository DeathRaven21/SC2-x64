#include "primitive_fixture.h"
#include "../src/moho/BoxSphere.h"

namespace primitives {
using namespace Moho::draw;
void Test(const Sample<Box3f>& s,unsigned index) {
    IntrBox3Sphere3 q(s.box,s.sphere);
    Check(&q.GetBox()==&s.box && &q.GetSphere()==&s.sphere);
    const auto v=s.velocity0-s.velocity1;
    const auto e=s.box.extent,c=s.sphere.center,d=c-e;
    const auto r=s.sphere.radius;
    Print(unsigned(q.Test()));
    Check(!q.Test(s.time,s.velocity1,s.velocity0) && !q.Find());
    Print(unsigned(q.Find(s.time,s.velocity1,s.velocity0)));
    Print(unsigned(q.GetIntersectionType()));
    Print(double(q.GetContactTime()));
    if (q.GetIntersectionType()==Intersector3f::Other)
        for (int i=0;i<3;++i) Print(q.GetContactPoint()[i]);
    if (q.GetIntersectionType()==Intersector3f::Point)
        for (int i=0;i<3;++i) Check(q.GetContactPoint()[i]==s.box.center[i]);
    Print(1./Sqrt(r*r));
    Print(double(q.VertexTime(d,v,r*r)));
    Print(double(q.EdgeTime({d.x,d.z},{v.x,v.z},v.x*v.x+v.z*v.z,r*r)));

    Vector3 out{13,17,19};
    auto result=[&](int code) { Print(code); Print(q.GetContactTime()); Print(out); };
    result(q.Face(e,c,v,out,index&1));
    result(q.Edge(e,c,v,out,index&1));
    result(q.JustEdge(c.y,e,{d.x,d.z},v,out));
    result(q.Vertex(e,c,v,out));
    Intersector3f base;
    Check(!base.Test() && !base.Find(s.time,s.velocity0,s.velocity1));
}
} // namespace primitives

int main(int argc,char** argv) {
    return primitives::Run<Moho::draw::Box3f>(argc,argv,primitives::Test);
}
