#include <cmath>
static int Run(int n) {
    using namespace floats;
    Random rng{0xb853a0};
    auto v = [&]() -> Vector3 { return {rng.Value(),rng.Value(),rng.Value()}; };
    auto m = [&]() -> Matrix3 { return {{v(),v(),v()}}; };
    for (int i = 0; i < n; ++i) {
        auto a = m(), b = m();
        Print(Product(a,b));
        auto p = v(), center = v(), normal = v();
        float radius = rng.Value();
        AxisAlignedBox box{{-500,-200,-300},{300,500,700}};
        OrientedBox ob{center,{{{1,0,0},{0,1,0},{0,0,1}}},{300,500,700}};
        if (i%3 == 0) ob.axes = a;
        Triangle tri{v(),v(),v()};
        Cone c{center,{0,0,1},rng.Value()/825.f};
        switch (i%12) {
        case 0: p = box.low; break;
        case 1: p = box.high; break;
        case 2: p = center; break;
        case 3: p = tri.a; break;
        case 4: normal = {}; break;
        case 5: p = center + Vector3{radius,0,0}; c.axis = {1,0,0}; c.cosine = 1; break;
        case 6: c.axis = normal; break;
        case 7: p.x = FromBits(0x7fc00003); break;
        case 8: radius = std::sqrt((p-center).Dot(p-center)); break;
        case 9: tri.a = tri.b = tri.c = center; normal = {}; break;
        case 10:
            tri = {{0,0,0},{1,0,0},{0,1,0}};
            normal = {0,0,1};
            p = {rng.Value()/500,rng.Value()/500,(int(rng.Next()%5)-2)*1.e-5f};
            break;
        }
        printf("%d%d%d%d%d%d\n",InVertexRegion(tri,normal,p),Contains(box,p),
            Contains(ob,p),Contains(Sphere{center,radius},p),Contains(c,p),Contains(c,p,radius));
    }
    return 0;
}
