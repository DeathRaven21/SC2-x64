#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>
namespace matrixops {
using M=gpg::Matrix4;
using V=gpg::Vector3;
using V4=gpg::Vector4;
using floats::Print;
using floats::Bits;
struct Input {
    M a,b;
    Pose parent,child;
    float fov,aspect,nearZ,farZ;
    V axis;
    int mode;
    int lane[4];
};
void Test(const Input&);
inline int Run(int count) {
    floats::Random r{0x521c90};
    auto f=[&] { return r.Value()/100; };
    auto fill=[&](M& a) { for (auto& row:a.row) for (auto& v:row) v=f(); };
    auto pose=[&] { return Pose{{f(),f(),f(),f()},{f(),f(),f()}}; };
    for (int i=0;i<count;++i) {
        Input t{};
        fill(t.a);
        fill(t.b);
        t.parent=pose();
        t.child=(i%4==0) ? t.parent : pose();
        t.fov=f();
        t.aspect=.1f+std::fabs(f());
        t.nearZ=-.1f-std::fabs(f());
        t.farZ=-100.f+f();
        t.axis={f(),f(),f()};
        t.mode=i%3;
        for (int j=0;j<4;++j) t.lane[j]=(i>>(2*j))&3;
        switch (i%21) {
        case 0: t.parent.rotation={1,0,0,0}; t.child=t.parent; t.fov=0; break;
        case 1: t.axis={0,0,1}; t.child.rotation={0,1,0,0}; break;
        case 2: t.axis={0,0,0}; t.child=t.parent; t.child.position[2]+=1; break;
        case 3: t.axis={1,1,1}; t.parent.rotation={0,0,0,0}; break;
        case 4: t.child.rotation.w+=1; t.fov=3.14159274f; break;
        case 5: t.child.rotation={0,0,-1,0}; t.axis={0,-1,0}; break;
        case 6: t.child=t.parent; t.child.position[0]+=1; break;
        case 7: t.fov=1.e-7f; t.axis={1.e-8f,1.e-9f,0}; break;
        case 8: t.axis={0x1p-23f,0,0}; break;
        case 9: t.axis={0x1.fffffep-24f,0,0}; break;
        case 10: t.axis={0x1.000002p-23f,0,0}; break;
        case 11: t.axis={0,0,0}; t.fov=-0.f; break;
        case 12: t.parent.rotation={.5f,.5f,.5f,.5f}; break;
        case 13: t.aspect=0.f; break;
        case 14: t.nearZ=t.farZ; break;
        case 15: t.child=t.parent; t.b.row[1][0]=t.b.row[1][1]; break;
        case 16: t.parent.rotation={1,0,0,0}; t.child.rotation={0,1,0,0}; break;
        default: break;
        }
        Test(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace matrixops
