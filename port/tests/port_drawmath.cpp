#include "drawmath_fixture.h"
#include "../src/moho/DrawMath.h"
namespace drawmath {
using namespace Moho::draw;
using floats::Print;

void Test(Case t) {
    Print(Floor(t.angle));
    Print(Ceil(t.angle));
    Print(double(Sine(t.angle)));
    Print(double(Cosine(t.angle)));
    Print(Sqrt(t.angle));
    Print(double(t.a.x));
    Print(double(t.a.y));
    Print(double(t.a.z));
    Print(double(t.a[t.i]));
    Print(unsigned(&t.a[t.i]==&t.a[t.j]));
    Print(unsigned(&t.a.z==&t.a[t.i]));
    Print(t.a-t.b);
    Point2 a{t.a.x,t.a.y},b{t.b.x,t.b.y};
    Print(a-b);
    Print(Cross(t.a,t.b));
    Print(Dot(t.a,t.b));
    Print(Length(t.a));
    Print(Unit(t.c));
    auto v=t.a;
    Print(Normalize(v));
    Print(v);
    auto m=Matrix(t.zero);
    Print(m);
    m.row[t.i][t.j]=t.c.y;
    Print(m);
    auto q=Rotation::Load({t.q[0],t.q[1],t.q[2],t.q[3]});
    Print(q);
    Print(q.ToMatrix());
    Print(q.Rotate(t.c));
    q=Rotation::Between(t.a,t.b,t.c);
    Print(q);
    Print(q.Rotate(t.c));
}
}
int main(int argc,char** argv) { return drawmath::Run(argc,argv); }
