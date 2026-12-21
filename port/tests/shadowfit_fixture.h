#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <cstdlib>
#include <cmath>
#include <cstdio>

namespace fitcase {
using floats::Bits;
using gpg::Vector3;
using gpg::Matrix3;
using gpg::Matrix4;
using Points=std::array<Point2,8>;

template<class T> void Dump(const T& v) {
    floats::Print(v);
}
template<class Test> int Exercise(int count) {
    Test test;
    floats::Random rng{0x6f31e911};
    auto number=[&] { return (int(rng.Next()%2048)-1024)/1024.f; };
    for (int i=0;i<count;++i) {
        Points poly;
        for (auto& p:poly) p={number(),number()};
        auto a=poly[4],b=poly[5],c=poly[6],d=poly[7];
        std::printf("%d ",i);
        test.HullCase(poly,a,b);
        Dump(test.Trap(a,b,c,d));
        Point2 n{number()*.1f,-.6f},f{number()*.2f,.4f};
        Point2 n2{n.x-1,n.y+f.x-n.x},f2{f.x-1,f.y+f.x-n.x};
        f.x+=.3f;
        f2.x+=.3f;
        std::array<Point2,2> nearFace{n,n2},farFace{f,f2},center{Point2{0,-.65f},Point2{number()*.1f,.45f}};
        for (int j=0;j<8;++j)
            poly[j]={(j&1 ? .7f : -.7f)+number()*.1f,number()};
        float percent=53.f+number()*31.f,width=.07f+.05f*number(),offset=.01f*number();
        Dump(test.Project(nearFace,farFace,center,poly,percent,width,offset));
        Matrix4 full={{{1.25f,0,0,0},{0,1.875f,0,0},{0,0,-1.01f,-1},{0,0,-2.f,0}}};
        Matrix4 focus=full;
        focus.row[2][2]=-1.12f;
        float shift=.001f+number()*.0005f;
        Matrix4 light={{{.01f,shift,0,0},{shift,.003f,0,0},{shift,-.01f,.001f,0},{0,-.6f,0,1}}};
        Dump(test.Warp(light,full,focus,{0,0,0},-2.f,128<<(i%4),88.f));
        std::printf("\n");
    }
    return 0;
}
} // namespace fitcase
