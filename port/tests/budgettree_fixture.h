#pragma once
#include "float_fixture.h"

namespace budgettree {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"budgettree:%d\n",line);std::abort(); }
}
inline void Emit(U value) { std::printf("%x,",value); }
inline float Amount(U n) { return float(int(n%511)-255)*.125f; }
template<class Driver> int Cases(int argc,char** argv) {
    floats::Random random{0x958340};
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Driver map;
        const U n=i%65;
        for (U j=0;j<n;++j) {
            // Both enum keys are signed. A reservation's entity ID is unsigned.
            U key=i%4==0 ? j:i%4==1 ? n-j:i%4==2 ? (j*17)%67:random.Next()%45;
            key-=n/2;
            map.Insert(key,random.Next()%255);
            if (j%7==1) map.Insert(key,random.Next()%255);
        }
        for (U kind=0;kind<3;++kind) {
            map.Dump(kind);
            U before=map.Size(kind);
            U edits=i%5==0 ? before:before*3/4;
            while (edits--) {
                U size=map.Size(kind);
                U slot=i%3==0 ? 0:i%3==1 ? size-1:random.Next()%size;
                map.Erase(kind,slot);
                Check(map.Size(kind)==size-1);
            }
            map.Dump(kind);
        }
        std::puts("");
    }
    return 0;
}
} // namespace budgettree
