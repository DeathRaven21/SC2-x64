#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace rotationmath {
using M=gpg::Matrix3;
using V=gpg::Vector3;
using floats::Print;
using floats::Bits;
struct Input {
    Q a,b;
    E angles;
    M axes;
    float step,t;
    unsigned component;
};
void Test(const Input&);
inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 4096;
    floats::Random r{0x51cd20};
    auto f=[&] { return r.Value()/200; };
    auto vec=[&] { return V{f(),f(),f()}; };
    auto q=[&] {
        float w=f(),x=f(),y=f(),z=f();
        float s=1.f/std::sqrt(w*w+x*x+y*y+z*z);
        return Q{w*s,x*s,y*s,z*s};
    };
    constexpr M identity{{{1,0,0},{0,1,0},{0,0,1}}};
    for (int i=0;i<count;++i) {
        Input a{q(),q(),{f(),f(),f()},{{vec(),vec(),vec()}},f(),.5f+f()*.2f,r.Next()%4};
        switch (i%23) {
        case 0: a.axes=identity; a.a=a.b={1,0,0,0}; break;
        case 1: a.axes={}; a.a={}; a.b={}; a.angles={}; break;
        case 2: a.axes=identity; a.axes.row[1]={0,0,1}; a.axes.row[2]={0,-1,0}; break;
        case 3: a.axes=identity; a.axes.row[0].x=-1; a.axes.row[2].z=-1; break;
        case 4: a.axes=identity; a.axes.row[0].x=-1; a.axes.row[1].y=-1; break;
        case 5: a.axes=identity; a.axes.row[1].y=-1; a.axes.row[2].z=-1; break;
        case 6: a.axes.row[2]={0,0,0}; a.step=0; break;
        case 7: a.axes.row[2]=a.axes.row[1]={0,1,0}; a.step=3.14159274f; break;
        case 8: a.a={-1,0,0,0}; a.b={1,0,0,0}; a.step=1.e-7f; break;
        case 9: a.b=a.a; a.b.x+=.001f; a.t=.5f; break;
        case 10: a.b=a.a; a.b.y-=1.e-7f; break;
        case 11: a.a={-2,2,3,4}; a.b={1,3,-4,-2}; break;
        case 12: a.a={0,1.e-6f,0,0}; a.b={0,0,0,0}; a.t=-1; break;
        case 13: a.t=0; a.step=-.25f; break;
        case 14: a.t=1; a.b.w=-a.b.w; break;
        case 15: a.axes.row[2]=a.axes.row[1]={1,1,-1}; break;
        case 16: a.axes.row[2]={0,.999f,1}; a.angles={0,-0.f,-0.f}; break;
        case 17: a.t=floats::FromBits(0x7fc00100); a.step=-0.f; break;
        case 18: a.a={1.e20f,-1.e20f,1.e20f,-1.e20f}; a.step=1.f; break;
        case 19: a.b={0.f,0.f,0.f,-1.f}; a.a={0.f,0.f,1.f,0.f}; a.angles={0,0,3.14159274f}; break;
        case 20: a.axes.row[2]={0,0,1.e-15f}; a.step=1.e-18f; break;
        case 21: a.a={0,0,0,-0.f}; a.b={0,-0.f,0,0}; a.angles={-0.f,0,0}; break;
        default: break;
        }
        Test(a);
        std::putchar('\n');
    }
    return 0;
}
} // namespace rotationmath
