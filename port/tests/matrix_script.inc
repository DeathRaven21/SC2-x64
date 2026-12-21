#include <cmath>
static int Run(int n) {
    floats::Random random{0xb8ec40};
    auto f = [&] { return random.Value()/200.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    for (int i = 0; i < n; ++i) {
        Vector3 a = v(), b = v(), c = v();
        float angle = random.Value(), scale = f();
        switch (i%14) {
        case 0: a = {}; angle = 0; break;
        case 1: a = {0,1,0}; break;
        case 2: a = {1,0,0}; angle = 1.57079637f; break;
        case 3: a = {0,0,1}; angle = -3.14159274f; break;
        case 4: a = {1.e-6f,-1,1.e-6f}; break;
        case 5: a = a*1.e-5f; break;
        case 6: a = {0.00316227766f,0,0}; break;
        case 7: a = {1.e-5f,1,1.e-5f}; break;
        case 8: a.x = floats::FromBits(0x7fc01234); break;
        case 9: a.x = floats::FromBits(0x80000000); scale = 0; break;
        case 10: angle *= 1.e12f; break;
        case 11: a = a*1.e20f; break;
        case 12: angle = f()*.00001f; break;
        case 13: a.y = floats::FromBits(0x7f801111); break;
        }
        float sine,cosine;
        TestSinCos(angle,sine,cosine);
        floats::Print(sine); floats::Print(cosine);
        floats::Print(TestReciprocal(scale));
        printf("%d%d ",TestGreaterEqual(a.x,scale),TestNearOne(a.x,scale));
        Vector3 normalized = b, temp = a;
        Normalize(a,normalized);
        NormalizeInPlace(temp);
        floats::Print(normalized); floats::Print(temp); floats::Print(Dot(a,b));
        if (a.Dot(a) > 1.e-5f && std::isfinite(a.Dot(a))) floats::Print(Direction(a));
        floats::Print(AxisAngle(a,angle));
        floats::Print(Diagonal(a));
        Matrix3 m = Columns(a,b,c), t;
        floats::Print(m); floats::Print(Determinant(m));
        for (bool transpose : {false,true}) {
            Transform(m,b,temp,transpose); floats::Print(temp);
            temp = c;
            Transform(m,temp,temp,transpose); floats::Print(temp);
        }
        Transpose(m,t); floats::Print(t);
        t = m; Transpose(t,t); floats::Print(t);
        Scale(m,scale); floats::Print(m);
        Matrix4 full = Expand(m); floats::Print(full);
        Scale(full,scale); floats::Print(full); floats::Print(Upper(full));
        putchar('\n');
    }
    float s,c;
    TestSinCos(0x1p63f,s,c);
    floats::Print(s); floats::Print(c);
    return 0;
}
