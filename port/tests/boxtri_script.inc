#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb88320};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        OrientedBox b{v(),fixture::Rotation(r),{std::abs(f()),std::abs(f()),std::abs(f())}};
        Triangle t{v(),v(),v()};
        switch (i%15) {
        case 0: t.a = t.b; break;
        case 1: t.a = b.center; break;
        case 2: t.c = t.b = t.a; break;
        case 3: b.extent = {}; break;
        case 4: b.axes = {{v(),v(),v()}}; break;
        case 5: b.extent.x = 0; break;
        case 6: b.center = {}; t.a = b.axes.Column(2)*b.extent.z; break;
        case 7: b.center = {}; t.b = t.c = t.a = b.axes.Column(1)*b.extent.y; break;
        case 8: b.center = b.center*.001f; t.a = v()*.001f; b.extent = b.extent*.001f; break;
        case 9: t.a = t.b + (t.c-t.b)*.5f; break;
        case 10: t.b.y = floats::FromBits(0x7fc00005); break;
        case 11: t.c.z = floats::FromBits(0x7fc00003); break;
        case 12: t.a = t.a*10000; t.b = t.b*10000; t.c = t.c*10000; break;
        }
        Vector3 normal = fixture::Normal(t);
        printf("%d%d%d\n",Intersects(b,t,normal),Intersects(b,t,v()),Intersects(b,t,{}));
    }
    return 0;
}
