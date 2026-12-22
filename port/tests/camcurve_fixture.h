#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace camcurve {
using gpg::Vector3;
using gpg::Matrix4;
template<class Log,class Sample> int Run(int argc,char** argv,Matrix4 hermite,Log log,Sample sample) {
    floats::Print(hermite);
    const int n=argc>1?std::atoi(argv[1]):16384;
    floats::Random rng{0x9c86b0};
    for (int i=0;i<n;++i) {
        auto value=[&] {
            if (i%7==5) return rng.Finite();
            if (i%7==6) return floats::FromBits(rng.Next());
            return rng.Value();
        };
        Matrix4 basis=hermite;
        if (i%7>2)
            for (auto& row:basis.row)
                for (float& x:row) x=value();
        Vector3 p[4];
        for (auto& v:p) v={value(),value(),value()};
        const float times[]={0.f,-0.f,.5f,1.f,-1.f,1.00001f,value(),rng.Value()/812.f};
        const float t=times[i%8];
        auto result=sample(basis,t,p);
        floats::Print(result);
        floats::Print(log(t));
        floats::Print(log(floats::FromBits(rng.Next()&0x7fffffff)));
        std::puts("");
    }
    return 0;
}
} // namespace camcurve
