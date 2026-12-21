#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <string>

namespace watertest {
using gpg::Vector3;
using gpg::Vector4;
using gpg::Matrix4;
using floats::Print;
using U=unsigned;

struct Sample {
    U flags,w,h,quality;
    bool change;
    float water,level,sigma,angle,gain,spacing;
    Matrix4 view,projection,combined;
    Vector4 lod;
    std::array<Vector4,4> shadow;
};

inline void Define(const char* key,const char* value,const char* technique) {
    std::printf("%s %s %s ",key,value,technique);
}
inline void Plane(U index,const Vector3* point,const Vector3* normal,const Matrix4* matrix) {
    Print(index);
    Print(unsigned(point!=nullptr));
    if (point) {
        Print(*point);
        Print(*normal);
        Print(*matrix);
    }
}
inline void Group(const Matrix4& projection,const Vector4& lod,float height,U pass) {
    Print(9u);
    Print(projection);
    Print(lod);
    Print(height);
    Print(pass);
}
inline void Taps(const Vector4* kernel,unsigned count) {
    Print(count);
    for (unsigned i=0;i<count;++i) Print(kernel[i]);
}
template<class Test>
int Exercise(int count) {
    floats::Random rng{0x79fbc237};
    Test test;
    for (int step=0;step<count;++step) {
        Sample s{};
        s.flags=unsigned(step);
        s.w=640+rng.Next()%2000;
        s.h=480+rng.Next()%1000;
        s.quality=unsigned(step/2)%4;
        s.change=(step/8)%2;
        s.water=rng.Value()/32;
        s.level=step%7?rng.Value()/32:0;
        s.sigma=(1+rng.Next()%600)/100.f;
        s.angle=rng.Value()*.01f;
        s.gain=rng.Value()*.02f;
        s.spacing=rng.Value()*.01f;
        float x=.8f+(rng.Next()%60)/100.f,y=.8f+(rng.Next()%60)/100.f;
        s.view={{{1,0,0,0},{0,x,y,0},{0,-y,x,0},{rng.Value(),rng.Value(),rng.Value(),1}}};
        s.projection={{{x,0,0,0},{0,y,0,0},{0,0,1.001f,1},{0,0,-.01f,0}}};
        if (step&16) {
            for (auto& row:s.view.row) for (auto& value:row) value=rng.Value()/20;
            for (auto& row:s.projection.row) for (auto& value:row) value=rng.Value()/80;
        }
        for (auto& row:s.combined.row) for (auto& element:row) element=rng.Value();
        s.lod={rng.Value(),rng.Value(),rng.Value(),rng.Value()};
        for (auto& v:s.shadow) v={rng.Value(),rng.Value(),rng.Value(),rng.Value()};
        std::printf("%d ",step);
        test.Step(s);
        std::puts("");
    }
    return 0;
}
} // namespace watertest
