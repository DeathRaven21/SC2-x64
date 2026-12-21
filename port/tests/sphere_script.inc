#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb89800};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Triangle t{v(),v(),v()};
        Sphere a{v(),std::abs(f())}, b{v(),std::abs(f())};
        Cone cone{b.center,v(),std::abs(f()*.5f)};
        float sine = std::abs(f()*.5f), range = std::abs(f());
        Plane plane{v(),f()};
        switch (i%20) {
        case 0: t.a = t.b; break;
        case 1: t.c = t.a; break;
        case 2: t.c = (t.a+t.b)*.5f; break;
        case 3: a.center = t.a; break;
        case 4: a.center = (t.b+t.c)*.5f; break;
        case 5: t.a = t.b = t.c; break;
        case 6: b.center = a.center; b.radius = 0; break;
        case 7: a.center = cone.apex; break;
        case 8: a.radius = 0; break;
        case 9: plane.normal = {}; break;
        case 10: cone.axis = {1,0,0}; cone.cosine = .6f; sine = .8f; break;
        case 11: a.radius = -a.radius; b.radius = -b.radius; break;
        case 12: a.center = {}; b.center = {a.radius+b.radius,0,0}; break;
        case 13: a.center = {}; b.center = {b.radius,0,0}; break;
        case 14: cone.axis = {}; break;
        case 15: sine = 0; break;
        case 16: a.center.z = floats::FromBits(0x7fc00123); break;
        case 17: a.center = {}; plane = {{0,1,0},a.radius}; break;
        case 18: t.b = t.b*.00001f; t.c = t.c*.00001f; break;
        }
        Vector3 q;
        floats::Print(ClosestPoint(t,a.center,q)); floats::Print(q);
        floats::Print(ClosestPoint(b,a.center,q)); floats::Print(q);
        q = a.center;
        floats::Print(ClosestPoint(t,q,q)); floats::Print(q);
        printf("%d%d%d%d%d%d\n",Intersects(a,t),Intersects(a,b),Intersects(a,cone,sine),
               Intersects(a,cone,sine,range),Intersects(a,Capsule{b.center,cone.axis,b.radius,range}),
               Intersects(a,plane));
    }
    return 0;
}
