#pragma once
#include "float_fixture.h"
#include <cstdlib>

namespace hulltest {
using U=unsigned;
using floats::Print;
struct Record {
    float x,y;
    U index,removed,source;
};
inline void Check(bool p) { if (!p) std::abort(); }

template<class V> int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x881d238};
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        V v;
        auto next=[&](U j) {
            float x,y;
            if (i%5==0) {
                x=float(j%3); y=float(j%2);
            } else if (i%5==1) {
                x=float(rng.Next()%5)*0x1p-25f; y=float(rng.Next()%5);
            } else {
                x=rng.Value(); y=rng.Value();
            }
            return Record{x,y,j,rng.Next()&1,rng.Next()%16};
        };
        auto dump=[&] {
            Print(v.Size()); Print(v.Capacity());
            for (U j=0;j<v.Size();++j) Print(v.Get(j));
        };
        Check(v.Size()==8 && v.Capacity()==8);
        for (U j=0;j<8;++j) {
            Check(v.Default(j));
            v.Set(j,next(j));
        }
        U pos=rng.Next()%9;
        v.Insert(pos,rng.Next()%5,rng.Next()%8);
        dump();
        v.Resize(6,next(9));
        v.Insert(rng.Next()%7,rng.Next()%5,rng.Next()%6);
        dump();
        v.Erase(1,1+rng.Next()%5);
        dump();
        U size=i<50 ? U(i):rng.Next()%125;
        v.Resize(size,next(12));
        for (U j=0;j<size;++j) v.Set(j,next(j));
        if (size>1 && i%7==0) {
            v.HeapAndPop();
            dump();
        }
        v.Sort(i%3==0 ? 0:i%3==1 ? 1:size);
        dump();
        std::puts("");
    }
    V::Limits();
    return 0;
}
} // namespace hulltest
