#include "collision_fixture.h"
static int Run(int n) {
    floats::Random random{0xb92250};
    auto f = [&] { return random.Value()/800.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Quaternion a{f(),f(),f(),f()}, b{f(),f(),f(),f()};
        float t = f();
        Vector3 angles = v()*12;
        Matrix3 m = fixture::Rotation(random), r = fixture::Rotation(random);
        switch (i%18) {
        case 0: a = {}; break;
        case 1: b = a; break;
        case 2: b = {-a.x,-a.y,-a.z,-a.w}; break;
        case 3: a = {0,.70710678f,0,.70710678f}; break;
        case 4: a = {0,0,0,1}; b = {0,0,0,-1}; break;
        case 5: a = {1.e-6f,1.e-6f,-1.e-6f,1.e-6f}; break;
        case 6: t = 0; break;
        case 7: t = 1; break;
        case 8: t = .5f; break;
        case 9: m = {{v(),v(),v()}}; r = {{v(),v(),v()}}; break;
        case 10: m = {}; break;
        case 11: m = r; break;
        case 12: angles = {}; break;
        case 13: m = {{{0,0,1},{0,1,0},{-1,0,0}}}; break;
        case 14: a = {0,0,0,1}; b = {0,0,0,.99999994f}; break;
        case 15: a = {0,0,0,1}; b = {0,0,0,1.0000001f}; break;
        case 16: a = {0,0,0,1}; b = {1,0,0,0}; break;
        }
        Vector3 start{a.x,a.y,a.z}, end{b.x,b.y,b.z};
        if (i%18 == 14 || i%18 == 15) {
            start = {1,0,0};
            end = {i%18 == 14 ? .999f : .99901f,.04f,0};
        }
        floats::Print(Blend(start,end,t)); floats::Print(BlendInPlace(start,end,t));
        floats::Print(ToMatrix(a)); floats::Print(ToMatrix4(a));
        floats::Print(FromMatrix(m)); floats::Print(FromMatrix4(ToMatrix4(b)));
        floats::Print(FromEuler(angles)); floats::Print(ToEuler(a));
        floats::Print(AxisAngle(angles,t));
        floats::Print(Forward(a)); floats::Print(Conjugate(a));
        floats::Print(Slerp(a,b,t)); floats::Print(Interpolate(m,r,t));
        putchar('\n');
    }
    return 0;
}
