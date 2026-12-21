#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb89360};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        OrientedBox b{v(),fixture::Rotation(r),{std::abs(f()),std::abs(f()),std::abs(f())}};
        Vector3 p = v(), d = v();
        Plane plane{v(),f()};
        float radius = std::abs(f()), length = std::abs(f()), cosine = std::abs(f()*.5f);
        switch (i%15) {
        case 0: p = b.center; break;
        case 1: b.axes = {{v(),v(),v()}}; break;
        case 2: b.extent = {}; break;
        case 3: d = {}; break;
        case 4: p = b.center+b.axes.Column(1)*b.extent.y; break;
        case 5: b.extent.y = 0; break;
        case 6: b.extent.z = -b.extent.z; break;
        case 7: cosine = 1; d = b.axes.Column(0); break;
        case 8: radius = 0; length = 0; break;
        case 9: p.z = floats::FromBits(0x7fc00123); break;
        case 10: p.x = p.y = p.z = 0; d = b.center; break;
        case 11: case 12:
            b = {{0,0,0},{{{1,0,0},{0,1,0},{0,0,1}}},{1,1,4}};
            plane = i%15 == 11 ? Plane{{0,0,1},2} : Plane{{0,1,0},2};
            p = {1+radius,0,0};
            break;
        case 13: plane.distance = plane.normal.Dot(b.center); break;
        }
        AxisAlignedBox a{b.center-b.extent,b.center+b.extent};
        Cone cone{p,d,cosine};
        Vector3 q;
        floats::Print(ClosestPoint(a,p,q)); floats::Print(q);
        floats::Print(ClosestPoint(b,p,q)); floats::Print(q);
        q = p;
        floats::Print(ClosestPoint(a,q,q)); floats::Print(q);
        q = p;
        floats::Print(ClosestPoint(b,q,q)); floats::Print(q);
        printf("%d%d%d%d%d\n",Intersects(b,Sphere{p,radius}),Intersects(b,cone),Intersects(b,cone,length),
               Intersects(b,Capsule{p,d,radius,length}),Intersects(b,plane));
    }
    return 0;
}
