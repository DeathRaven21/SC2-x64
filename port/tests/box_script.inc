#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb87410};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    auto e = [&]() -> Vector3 { return {std::abs(f()),std::abs(f()),std::abs(f())}; };
    auto rotation = [&] { return fixture::Rotation(r); };
    const Matrix3 id{{{1,0,0},{0,1,0},{0,0,1}}};
    for (int i = 0; i < n; ++i) {
        OrientedBox a{v(),rotation(),e()}, b{v(),rotation(),e()};
        Sphere sphere{v(),f()};
        Plane plane{v(),f()};
        switch (i%12) {
        case 0: case 1:
            a.axes = b.axes = id;
            a.center = {};
            b.center = a.extent + b.extent;
            if (i%12) b.center.x += 1.e-5f*(b.extent.x+b.extent.y+b.extent.z);
            break;
        case 2: a.axes = {{v(),v(),v()}}; b.axes = {{v(),v(),v()}}; break;
        case 3: a.extent = {}; b.extent = {}; break;
        case 4: a.center = b.center; break;
        case 5: a.extent = {1,1,1}; a.center = {}; sphere = {{0,0,2},1}; plane = {{1,0,0},1}; break;
        case 6: b = a; break;
        case 7: b.extent.z = 0; a.extent.x = 0; break;
        case 8: b.axes = a.axes; b.center = a.center + a.axes.Column(2)*(a.extent.z+b.extent.z); break;
        case 9: b.center = b.center*4.f; break;
        case 10: a.center.x = floats::FromBits(0x7fc00001); break;
        }
        AxisAlignedBox box{a.center-a.extent, a.center+a.extent};
        AxisAlignedBox inner{b.center-b.extent,b.center+b.extent};
        printf("%d%d%d%d%d%d\n", Contains(box,inner),Intersects(box,sphere),Intersects(box,plane),
               Intersects(box,b),Intersects(a,b),Intersects(b,a));
    }
    return 0;
}
