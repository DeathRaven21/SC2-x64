#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace drawmath {
using gpg::Vector3;
using gpg::Matrix3;

struct Case {
    Vector3 a,b,c;
    float q[4],angle;
    int i,j;
    bool zero;
};
void Test(Case t);

inline int Run(int argc,char** argv) {
    const int count=argc>1 ? std::atoi(argv[1]) : 8192;
    floats::Random r{0x459820};
    auto vector=[&]() { return Vector3{r.Value(),r.Value(),r.Value()}; };
    for (int n=0;n<count;++n) {
        Case t{vector(),vector(),vector(),{},r.Value(),int(r.Next()%3),int(r.Next()%3),(n&1)!=0};
        for (auto& v:t.q) v=r.Value();
        if (n%19==0) t.q[0]=floats::FromBits(0x7f800001u);
        switch (n%16) {
        case 0: t.a={}; t.b={}; break;
        case 1: t.b=t.a*(-1.f); break;
        case 2: t.a=t.b; break;
        case 3: t.b={}; break;
        case 4: t.a={}; break;
        case 5: t.a={1.e-6f,0,0}; break;
        case 6: t.a={1.0000001e-6f,0,0}; break;
        case 7: t.a={0,0,1}; t.b={0,0,-1}; t.c={}; break;
        case 8: t.a={0,0,1}; t.b={1.e-7f,0,-1}; break;
        case 9: t.a={0,0,1}; t.b={1.e-5f,0,-1}; break;
        case 10: t.a={-0.f,0,-0.f}; t.angle=-0.f; break;
        case 11: t.c={1.e-9f,-2.e-9f,3.e-9f}; break;
        case 12: t.a={r.Finite(),r.Finite(),r.Finite()}; t.angle=r.Finite(); break;
        default: break;
        }
        Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace drawmath
