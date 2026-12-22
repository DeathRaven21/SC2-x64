#pragma once
#include "float_fixture.h"

namespace ornamentslots {
using U=std::uint32_t;
inline U trial,seen,order;
inline void Check(bool value,U line=__builtin_LINE()) {
    if (!value) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
inline void Release(U id) {
    Check(id && id<=7 && !(seen&(1u<<id)));
    seen|=1u<<id;
    order=16*order+id;
}
template<class V> void Dump(const V& v) {
    std::printf("%u/%u/%x",v.Size(),v.Capacity(),order);
    for (U i=0;i<v.Size();++i) std::printf(" %x",v.Read(i));
    std::putchar('\n');
}
template<class V> int Run(int argc,char** argv) {
    V::Setup();
    const U count=argc>1 ? U(std::strtoul(argv[1],nullptr,10)) : 512;
    floats::Random r{0x251928c};
    for (trial=0;trial<count;++trial) {
        seen=order=0;
        V v;
        // Force a relocation, both in-place insertion branches and an
        // overlapping erase. Some source elements are themselves displaced.
        for (U i=0;i<8;++i) v.Insert(i,1,i%7,false);
        v.Insert(4,8,1,true);
        v.Erase(1,9);
        v.Insert(2,3,4,true);
        v.Insert(10,4,10,true);
        v.Copy();
        Dump(v);
        for (U i=0;i<24;++i) {
            auto n=v.Size();
            U first=r.Next()%(n+1);
            if (n && (n>40 || (r.Next()&3)==0)) {
                U last=first+r.Next()%(n-first+1);
                v.Erase(first,last);
            } else {
                bool alias=n && ((r.Next()&1)!=0);
                U source=r.Next()%(alias ? n : 7u);
                U length=r.Next()%7;
                v.Insert(first,length,source,alias);
            }
            if (!(i%7)) v.Copy();
            Dump(v);
        }
        v.Unroot();
        while (v.Size()) {
            U i=r.Next()%v.Size();
            v.Erase(i,i+1+r.Next()%(v.Size()-i));
            Dump(v);
        }
        Check(seen==0xfeu);
    }
    V::Finish();
    return 0;
}
} // namespace ornamentslots
