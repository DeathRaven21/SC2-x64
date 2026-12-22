#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace camcurve {
using gpg::Vector3;
using gpg::Matrix4;
template<class Sample> int Run(int argc,char** argv,Sample sample) {
    const int n=argc>1?std::atoi(argv[1]):16384;
    floats::Random rng{0x9c86b0};
    for (int i=0;i<n;++i) {
        auto value=[&] {
            if (i%7==5) return rng.Finite();
            if (i%7==6) return floats::FromBits(rng.Next());
            return rng.Value();
        };
        Matrix4 basis{{{2,-2,1,1},{-3,3,-2,-1},{0,0,1,0},{1,0,0,0}}};
        if (i%7>2)
            for (auto& row:basis.row)
                for (float& x:row) x=value();
        Vector3 p[4];
        for (auto& v:p) v={value(),value(),value()};
        const float times[]={0.f,-0.f,.5f,1.f,-1.f,1.00001f,value(),rng.Value()/812.f};
        const float t=times[i%8];
        auto result=sample(basis,t,p);
        floats::Print(result);
        std::puts("");
    }
    return 0;
}
} // namespace camcurve
