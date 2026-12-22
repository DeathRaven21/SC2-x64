#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace dockvector {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Data { U id,bits,slots; };
inline void Show(Data entry) { std::printf(" %x:%x:%x",entry.id,entry.bits,entry.slots); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        T d(i%7?0:i%24);
        U count=i%77;
        for (U k=0;k<count;++k) {
            U seed=i*0x57bd57bdu+k*0xe52a7u;
            U index=k?(i+k)%4==0?k:(seed>>11)%(k+1):0;
            U source=k && k%3==0?(seed>>4)%k:k;
            Data data{12345u+seed,seed^(i*17+k*23),3u*seed};
            d.Insert(index,data,source,index==k && (i+k)%3==1);
        }
        d.Dump();
    }
    T::Limit();
    return 0;
}
} // namespace dockvector
