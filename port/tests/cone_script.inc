#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb89c80};
    auto f = [&] { return r.Value()/500.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Cone cone{v(),v(),std::abs(f())*.6f};
        Triangle t{v(),v(),v()};
        Capsule capsule{v(),v(),std::abs(f()),std::abs(f())};
        float sine = std::abs(f()), range = std::abs(f());
        switch (i%17) {
        case 0: t.a = t.b; break;
        case 1: t.a = cone.apex; break;
        case 2: cone.axis = {0,1,0}; cone.cosine = .6f; sine = .8f; break;
        case 3: t.c = t.a+(t.b-t.a)*.5f; break;
        case 4: capsule.origin = cone.apex; break;
        case 5: capsule.length = 0; break;
        case 6: capsule.radius = 0; break;
        case 7: capsule.direction = cone.axis; break;
        case 8: sine = 0; break;
        case 9: cone.axis = {}; break;
        case 10: cone.cosine = 1; break;
        case 11: cone.cosine = 0; break;
        case 12: t.c = (t.a+t.b)*(-1.f); cone.apex = {}; break;
        case 13: cone.axis = {0,0,-1}; t.a.z = t.b.z = t.c.z = -3; cone.apex = {}; cone.cosine = .999999f; break;
        case 14: t.a = t.a*100; t.b = t.b*100; t.c = t.c*100; break;
        case 15: cone.axis.y = floats::FromBits(0x7fc01234); break;
        }
        Vector3 normal = fixture::Normal(t);
        printf("%d%d%d%d%d\n",Intersects(cone,t,normal),Intersects(cone,t,{}),Intersects(cone,t,v()),
               Intersects(cone,sine,capsule),Intersects(cone,sine,range,capsule));
    }
    return 0;
}
