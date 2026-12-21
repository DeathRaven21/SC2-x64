#include "shape_batch.h"
#include "wireprim_fixture.h"
#include "../src/moho/WirePrimitives.h"
#include "gpg/fastvector.h"

namespace shapes {
using namespace Moho::draw;

template<class T>
void Inserts(const T* values) {
    gpg::fastvector_n<T,8> v;
    auto report=[&]() { Storage(v.begin(),v.end(),v.mCapacity,v.mStart!=v.mOriginal); };
    auto insert=[&](int at,int first,int count) {
        v.InsertRange(v.begin()+at,values+first,values+first+count);
        report();
    };
    insert(0,0,3);
    insert(1,3,1);
    insert(3,4,3);
    insert(2,7,5);
    insert(5,12,11);
    v.ResetStorage();
    report();
    v.ResetStorage();
    report();
}
void Test(Session& s,const Case& t) {
    Vertex initial;
    floats::Print(initial.color);
    floats::Print(IdentityRotation);
    Rotation rotation{t.q[0],t.q[1],t.q[2],t.q[3]};
    floats::Print(rotation);
    Inserts(t.vertices);
    Inserts(t.indices);
    s.DrawTriangle(t.vertices[0],t.vertices[1],t.vertices[2]);
    DrawWireEllipse(s,t.origin,t.x,t.y);
    DrawWireCircle(s,t.origin,t.z,t.r);
    s.Flush();
    DrawWireSphere(s,t.origin,t.r);
    s.Flush();
    DrawAxes(s,t.origin,rotation,t.r);
    DrawAxes(s,t.matrix,t.r);
    DrawWireBox(s,{t.origin,{t.x,t.y,t.z},t.extent},t.color);
    DrawWireQuad(s,t.origin,t.x,t.y,t.color);
}
}
int main(int argc,char** argv) { return shapes::Run(argc,argv); }
