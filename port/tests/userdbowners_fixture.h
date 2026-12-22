#pragma once
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace userdbowners {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        for (bool research:{false,true}) {
            Host db(research,i%255,i%17!=0);
            U count=i%17==0?0:i%25;
            for (U j=0;j<count;++j) {
                U key=((i+1)%255<<24)+(j*19%13);
                db.Watch(j,key,(i+j)%2!=0,i*31+j);
            }
            db.Describe();
            db.Release();
            db.Validate();
        }
        std::puts("");
    }
    return 0;
}
} // namespace userdbowners
