#pragma once
#include "float_fixture.h"

namespace iconvector {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Input {
    U entity,army,pos[3],id[3],bits;
};
inline Input Make(floats::Random& rng,U i) {
    Input v{};
    v.entity=rng.Next()%4;
    v.army=rng.Next()%3;
    for (U j=0;j<3;++j) {
        v.pos[j]=rng.Next();
        v.id[j]=rng.Next()%5;
    }
    v.bits=rng.Next()&31u;
    if (i%3==0) v.pos[i%5%3]=0x7f800001u | (rng.Next()&0x803fffffu);
    if (i%7==1) v.pos[1]=0x80000000u;
    return v;
}

template<class Layer> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0xa62f00u};
    for (U i=0;i<n;++i) {
        Layer items;
        items.Reserve(i%7);
        for (U j=0;j<12+i%9;++j) {
            U count=items.Size(),at=rng.Next()%(count+1);
            if (j%5==2 && count) items.Alias(at,rng.Next()%count);
            else items.Insert(j%4?at:count,Make(rng,i+j),j%4==0);
            if (j%5==4) items.Reserve(rng.Next()%18);
            Print(items.Capacity());
        }
        items.Dump();
        U first=rng.Next()%(items.Size()+1);
        U last=first+rng.Next()%(items.Size()+1-first);
        items.Erase(first,last);
        items.Dump();
        items.Clear();
        items.Dump();
        items.Insert(0,Make(rng,i),false);
        items.Dump();
        items.Release();
        items.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace iconvector
