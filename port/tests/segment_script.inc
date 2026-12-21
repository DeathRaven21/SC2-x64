#include <cmath>
static int Run(int n) {
    using namespace floats;
    Random random{0xb85a40};
    auto f = [&] { return random.Value()/200.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Segment s{v(),v()}, line{v(),v()};
        Vector3 p = v();
        Triangle tri{v(),v(),v()};
        AxisAlignedBox box{{-1,-1,-1},{1,1,1}};
        OrientedBox ob{v(),{{{1,0,0},{0,1,0},{0,0,1}}},{1,2,3}};
        if (i%3 == 1) ob.axes = {{v(),v(),v()}};
        float radius = std::abs(f());
        Cone cone{p,{0,0,1},f()/5};
        Capsule cap{v(),v(),radius,f()};
        switch (i%20) {
        case 0: s.b = s.a; break;
        case 1: line.b = line.a; break;
        case 2: s.a = tri.a; s.b = tri.c; break;
        case 3: s.b = tri.b; break;
        case 4: s.a = p; break;
        case 5: s.b = p; break;
        case 6: line = s; break;
        case 7: s = {p,p}; line = s; break;
        case 8: line.b = line.a + (s.b-s.a); break;
        case 9: s.a = box.low; s.b = box.high; break;
        case 10: s.b = s.a + v()*0.0001f; break;
        case 11: tri.a = tri.b; break;
        case 12: cone.axis = v(); break;
        case 13: box.high = v(); box.low = v(); break;
        case 14: s.a = p = ob.center; break;
        case 15: case 16: case 17:
            tri.a.z = tri.b.z = tri.c.z = 0;
            s.a.z = i%20 == 15 ? 0.f : 1.e-6f;
            s.b.z = i%20 == 17 ? 1.e-4f : 0.f;
            break;
        case 18:
            s = {{-1,0,0},{1,0,0}};
            p = {0,1,0};
            radius = 1;
            cap = {{-1,0,0},{1,0,0},1,2};
            break;
        case 19: s.b = s.a + Vector3{0,0,-1.e-5f}; break;
        }
        Vector3 a, b, q;
        float r,t,u;
        float d = ClosestPoint(s,p,q,u);
        float e = ClosestLineSegment(line,s,a,b,r,t);
        Print(q); Print(u); Print(d); Print(a); Print(b); Print(r); Print(t); Print(e);
        printf("%d%d%d%d%d%d%d%d\n", Contains(cap,p), Intersects(s,tri), Intersects(s,box),
            Intersects(s,ob), Intersects(s,Sphere{p,radius}), Intersects(s,cone),
            Intersects(s,cone,radius), IntersectsLine(line,cap));
    }
    return 0;
}
