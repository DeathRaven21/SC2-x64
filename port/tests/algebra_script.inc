#include "collision_fixture.h"
static int Run(int n) {
    floats::Random r{0xb8f3c0};
    auto f = [&] { return r.Value()/400.f; };
    auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
    const Matrix3 id{{{1,0,0},{0,1,0},{0,0,1}}};
    for (int i = 0; i < n; ++i) {
        Matrix3 a{{v(),v(),v()}}, b{{v(),v(),v()}};
        float tolerance = std::abs(f())*1.e-5f, scale = f();
        switch (i%15) {
        case 0: a = id; tolerance = 0; break;
        case 1: a = fixture::Rotation(r); tolerance = 1.e-7f; break;
        case 2: a = fixture::Rotation(r); a.row[1].x += tolerance; break;
        case 3: a.row[1] = a.row[2]; break;
        case 4: for (auto& row : a.row) row.y = row.x; break;
        case 5: a = id; a.row[1].y = 1.e-5f; break;
        case 6: a = id; a.row[2].z = -1.0001e-5f; break;
        case 7: a = id; a.row[0].x -= tolerance; break;
        case 8: a = id; a.row[2].x = tolerance; break;
        case 9: a = fixture::Rotation(r); tolerance = 0; break;
        case 10: a.row[2].z = floats::FromBits(0x7fc02345); break;
        case 11: a = fixture::Rotation(r); tolerance = -tolerance; break;
        case 12: scale = 0; break;
        case 13: tolerance = std::abs(f()); break;
        }
        Matrix3 out;
        printf("%d%d ",Identity(a,tolerance),Orthonormal(a,tolerance));
        if (a.Column(0).Dot(a.Column(0)) > 1.e-5f) {
            out = Basis(a);
            floats::Print(out);
            printf("%d ",Orthonormal(out,tolerance));
            out = a;
            BasisInPlace(out); floats::Print(out);
        }
        Inverse(a,out); floats::Print(out);
        out = a; Inverse(out,out); floats::Print(out);
        floats::Print(Negate(a)); floats::Print(Add(a,b)); floats::Print(Sub(a,b));
        floats::Print(Scale(a,scale)); floats::Print(Divide(a,scale));
        Multiply(a,b,out); floats::Print(out);
        out = a; Multiply(out,b,out); floats::Print(out);
        out = b; Multiply(a,out,out); floats::Print(out);
        putchar('\n');
    }
    return 0;
}
