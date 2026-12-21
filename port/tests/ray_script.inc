#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb8ac20};
    auto f = [&] { return r.Value()/350.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Triangle tri{v(),v(),v()};
        Plane plane{v(),f()};
        OrientedBox box{v(),fixture::Rotation(r),{std::abs(f()),std::abs(f()),std::abs(f())}};
        Sphere s{v(),std::abs(f())};
        Vector3 p = v(), d = v();
        float scale = std::abs(f());
        switch (i%24) {
        case 0: p = tri.a; break;
        case 1: case 2: case 3: case 4:
            p.z = tri.a.z = tri.b.z = tri.c.z = 0;
            d.z = 0;
            if (i%24 == 2) d = tri.b-tri.a;
            if (i%24 == 3) d = tri.b-p;
            if (i%24 == 4) d = d*1.e-4f;
            plane = {{0,0,1},0};
            break;
        case 5: d = {}; break;
        case 6: d = tri.a-p; break;
        case 7: d = (tri.a+tri.b+tri.c)*(1.f/3.f)-p; break;
        case 8: d = p-(tri.a+tri.b+tri.c)*(1.f/3.f); break;
        case 9: tri.a = tri.b; break;
        case 10: d = tri.b-tri.a; p = (tri.a+tri.b)*.5f; break;
        case 11: d.y = 1.e-5f; plane = {{0,1,0},p.y}; break;
        case 12: d.z = 0; plane = {{0,0,1},p.z}; break;
        case 13: s = {{0,0,0},1}; p = {-1,1.000001f,0}; d = {1,0,0}; break;
        case 14: p = s.center; break;
        case 15: s.center = p; plane.distance = p.Dot(plane.normal); break;
        case 16: scale = 0; break;
        case 17: p = box.center; break;
        case 18: box.axes = {{v(),v(),v()}}; break;
        case 19: box.extent = {}; break;
        case 20: s.radius = -s.radius; scale = -scale; break;
        case 21: d.y = floats::FromBits(0x7fc0abcd); break;
        case 22: d = d*1.e-6f; break;
        }
        Vector3 contact{91,92,93};
        float t[7] = {-123,-123,-123,-123,-123,-123,-123};
        printf("%d%d%d%d%d%d%d ",LineTriangle(tri,p,d,t[0]),RayTriangle(tri,p,d,t[1]),
               LinePlane(plane,p,d,t[2]),RayPlane(plane,p,d,t[3]),RaySphere(s,p,d,t[4]),
               RayBox(box,p,d,t[5]),SweepSphere(s,d,scale,plane,t[6],contact));
        floats::Print(t); floats::Print(contact); putchar('\n');
    }
    return 0;
}
