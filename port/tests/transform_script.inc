#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb90050};
    auto f = [&] { return r.Value()/110.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Vector3 d = v(), p = v(), t,u;
        Quaternion q{f(),f(),f(),f()}, rot;
        Matrix4 m;
        for (auto& row : m.row) for (float& x : row) x = f();
        switch (i%13) {
        case 0: d = {}; break;
        case 1: d = {0,1,0}; break;
        case 2: d = {0,-1,0}; break;
        case 3: d = {1.e-5f,-1.e-5f,1.e-5f}; break;
        case 4: d = {0,0,-1}; break;
        case 5: d = {1.0001e-5f,0,0}; break;
        case 6: d = d*1.e10f; break;
        case 7: q = {}; break;
        case 8: m = Compose(q,p); break;
        case 9: m = {}; break;
        case 10: m.row[0][3] = m.row[1][3] = m.row[2][3] = 0; break;
        case 11: d.x = floats::FromBits(0x80000000); break;
        }
        floats::Print(Rotation(d));
        if (d.Dot(d) > 1.e-5f) {
            floats::Print(Facing(d)); floats::Print(Facing(d,p));
        }
        floats::Print(Compose(q,p)); floats::Print(Forward(m));
        Extract(m,rot,t); floats::Print(rot); floats::Print(t);
        Extract(m,u,t); floats::Print(u); floats::Print(t);
        Vector4 x{p.x,p.y,p.z,q.w}, y;
        Transform(m,x,y); floats::Print(y);
        Transform(m,x,x); floats::Print(x);
        Point(m,p,y); floats::Print(y);
        for (int mode = 0; mode < 3; ++mode) {
            Transform3(m,p,u,mode); floats::Print(u);
            u = p;
            Transform3(m,u,u,mode); floats::Print(u);
        }
        putchar('\n');
    }
    return 0;
}
