#pragma once
#include "float_fixture.h"
#include <vector>

namespace neural {
using U=std::uint32_t;
using Row=std::vector<float>;
using floats::Print;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }

inline Row Data(floats::Random& rng,U count) {
    Row row(count);
    for (auto& value:row) value=(int(rng.Next()%211)-105)/91.f;
    return row;
}

template<class Driver> int Cases(int argc,char** argv) {
    unsigned n=argc>1 ? std::atoi(argv[1]):256;
    floats::Random rng{0x666fd0};
    for (U i=0;i<n;++i) {
        U inputs=i%53==0 ? 34:1+rng.Next()%9;
        U hidden=i%53==0 ? 23:1+rng.Next()%7;
        U outputs=1+rng.Next()%8;
        Driver net;
        net.Init(rng.Next(),inputs,hidden,outputs);
        net.Dump();
        net.Options(i&1,i&2);
        if (i%3==1) {
            Row a=Data(rng,inputs*hidden+1),b=Data(rng,hidden);
            Row c=Data(rng,hidden*outputs),d=Data(rng,outputs+2);
            net.Weights(a,b,c,d);
        }
        for (int j=-1;j<=int(inputs);++j) net.Input(j,float(int(rng.Next()%16)-7)/4.f);
        for (int j=-1;j<=int(outputs);++j) net.Target(j,float(j%3)*.5f);
        net.Forward();
        net.Sample();
        net.Back();
        net.Dump();
        Row a=Data(rng,inputs+(i%3)-1),b=Data(rng,outputs+((i/3)%3)-1);
        net.Train(a,b,int(i%6)-1);
        net.Sample();
        net.Forward();
        net.Sample();
        net.Dump();
        net.Clear();
        net.Dump();
        net.Init(i,3,2,5);
        net.Forward();
        net.Sample();
    }
    return 0;
}
} // namespace neural
