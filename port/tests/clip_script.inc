#include "collision_fixture.h"

static void Dump(const VertexList& list) {
    printf("%u/%u ",unsigned(list.Size()),unsigned(list.Capacity()));
    for (size_t i = 0; i < list.Size(); ++i) floats::Print(list[i]);
}
static int Run(int n) {
    floats::Random r{0xb8dc50};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    VertexList front, back;
    for (int i = 0; i < n; ++i) {
        Triangle t{v(),v(),v()};
        Cone cone{v(),v(),std::abs(f())*.5f};
        float range = std::abs(f());
        Plane plane{v(),f()};
        switch (i%15) {
        case 0: plane = {{0,0,1},0}; t.a.z = t.b.z = t.c.z = 0; break;
        case 1: plane = {{1,0,0},0}; t.a.x = -.001f; t.b.x = .001f; t.c.x = 1; break;
        case 2: plane = {{1,0,0},0}; t.a.x = .001001f; t.b.x = -.001001f; break;
        case 3: t.b = t.a; break;
        case 4: plane.distance = plane.normal.Dot(t.a); break;
        case 5: plane = {}; break;
        case 6: plane = {fixture::Normal(t),0}; plane.distance = plane.normal.Dot(t.b); break;
        case 7: cone.axis = {0,1,0}; cone.cosine = .8f; break;
        case 8: cone.apex = t.c; break;
        case 9: cone.cosine = 1; break;
        case 10: range = 0; break;
        case 11: t.a = t.a*.0001f; t.b = t.b*.0001f; plane.distance = 0; break;
        case 12: plane.normal.x = floats::FromBits(0x7fc00001); break;
        }
        front.Clear();
        back.Clear();
        ClipTriangle(t,plane,front,back);
        Dump(front); Dump(back);
        VertexList fresh, other;
        ClipTriangle(t,plane,fresh,other);
        Dump(fresh); Dump(other);
        if (!(i%64)) {
            VertexList list;
            for (int j = 0; j < 20; ++j) list.Append(v());
            Dump(list);
            list.ResizeSix();
            Dump(list);
        }
        printf("%d\n",Intersects(cone,range,t,fixture::Normal(t)));
    }
    return 0;
}
