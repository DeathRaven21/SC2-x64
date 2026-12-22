#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include <cstdlib>

namespace volumes {
using U=unsigned;
using floats::Print;
inline void Check(bool p) { if (!p) std::abort(); }
template<class F> void Volume(const F& f) {
    auto dump=[](const auto& list) {
        Print(U(list.size()));
        Print(U(list.capacity()));
        for (U j=0;j<list.size();++j) Print(list[j]);
    };
    dump(f.planes);dump(f.equations);dump(f.negative);dump(f.positive);
}
template<class Host> int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random random{0x6ac387};
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        Host data(i%5 ? 0:12);
        U order[20]{};
        for (U j=0;j<20;++j) order[j]=random.Next()%17;
        U size=i<16 ? U(i) : random.Next()%16;
        for (U j=0;j<size;++j) {
            gpg::Plane p{{random.Value(),random.Value(),random.Value()},random.Value()};
            if (j%3==0) p.normal.y=-0.f;
            if (j%5==1) p.distance=floats::FromBits(0x7f801234);
            U index=j%3 ? random.Next()%(j+1) : j;
            data.Add(index,p,j%3==0,j%4==3);
            Print(data.Capacity());
        }
        data.DumpVolume();
        data.Reserve(i%7==0 ? 2000:i%9);
        data.Range(0,order,order+4);
        data.Dump();
        data.Range(2,order+4,order+10);
        data.Dump();
        data.Range(3,order+7,order+9);
        data.Dump();
        for (U j=0;j<size;++j) data.Append(order[j]);
        data.Dump();
        data.Reset();
        data.Dump();
        data.Append(order[16]);
        data.Dump();
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace volumes
