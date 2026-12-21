#pragma once
#include "float_fixture.h"

namespace dbhelpers {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U i) { std::printf("%08x ",i); }

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U k=0;k<count;++k) {
        Driver d;
        floats::Random random{k+0x7707c0};
        for (U i=0;i<k%5;++i) d.Append(i);
        d.First();
        U n=1+k%31;
        for (U i=0;i<n;++i) {
            U key=i==0 ? 0:i==1 ? ~0u:random.Next();
            d.AddPool(key,random.Next()%41+1);
        }
        d.Pools();
        while (d.Size()) {
            U index=k%4==0 ? 0:k%4==1 ? d.Size()-1:random.Next()%d.Size();
            d.Erase(index);
        }
        d.Pools();
        for (U i=0;i<n+4;++i) {
            U index=k%3==0 ? i:k%3==1 ? 0:random.Next()%(i+1);
            U owner=random.Next()%5;
            U a=random.Next(),b=random.Next();
            d.Insert(index,owner,a,b,i);
        }
        for (U i=0;i<8;++i) {
            U count=n+4+i;
            U source=random.Next()%count;
            d.Copy(random.Next()%(count+1),source);
        }
        d.Records();
        d.Cleanup(k);
        std::puts("");
    }
    return 0;
}
} // namespace dbhelpers
