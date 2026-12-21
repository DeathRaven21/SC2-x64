#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb8d760};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Triangle tri{v(),v(),v()};
        Plane plane{v(),f()};
        Capsule a{v(),v(),std::abs(f()),std::abs(f())};
        Capsule b{v(),v(),std::abs(f()),std::abs(f())};
        switch (i%20) {
        case 0: b.direction = a.direction; break;
        case 1: a.origin = tri.a; break;
        case 2: tri.a = tri.c; break;
        case 3: a.direction = {}; break;
        case 4: b.length = 0; break;
        case 5: a.direction = tri.c-tri.a; break;
        case 6: plane = {{0,1,0},a.origin.y}; break;
        case 7: a.length = 0; break;
        case 8: a.radius = b.radius = 0; break;
        case 9: b.origin = a.origin; break;
        case 10: a.direction = tri.b-a.origin; a.length = 1; break;
        case 11: a.direction = (tri.a+tri.b+tri.c)*(1.f/3.f)-a.origin; a.length = 1.000001f; break;
        case 12: a.direction = a.direction*.0001f; break;
        case 13: b.direction = b.direction*.0001f; break;
        case 14: tri.a.z = tri.b.z = tri.c.z = a.origin.z = a.direction.z = 0; break;
        case 15: plane.normal = {}; break;
        case 16: plane = {{0,1,0},0}; a.direction.y = 0; break;
        case 17: b = a; break;
        case 18: tri.c = tri.b = tri.a; break;
        }
        Vector3 p,q;
        float t,u;
        floats::Print(ClosestPoint(plane,a.origin,p)); floats::Print(p);
        floats::Print(ClosestLines(a.origin,a.direction,b.Endpoints(),p,q,t,u));
        floats::Print(p); floats::Print(q); floats::Print(t); floats::Print(u);
        floats::Print(ClosestSegmentPlane(a.Endpoints(),plane,p,q,t));
        floats::Print(p); floats::Print(q); floats::Print(t);
        Vector3 normal = fixture::Normal(tri);
        floats::Print(ClosestSegmentTriangle(a.Endpoints(),tri,normal,p,q));
        floats::Print(p); floats::Print(q);
        floats::Print(ClosestSegmentTriangle(a.Endpoints(),tri,{},p,q));
        floats::Print(p); floats::Print(q);
        printf("%d%d%d\n",Intersects(a,tri,normal),Intersects(a,b),Intersects(b,a));
    }
    return 0;
}
