#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace eventtest {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Test> int Run(int argc,char** argv) {
    U trials=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<trials;++i) {
        U state=i+0xa4d770;
        auto random=[&](U bound) { state=1664525*state+1013904223;return (state>>8)%bound; };
        Test t;
        t.Begin(random(22),random(9));
        U n=random(9);
        t.Resize(n);
        t.Trace();
        for (U k=0;k<21;++k) {
            if (n && random(4)) {
                U z=random(n);
                if (random(7)==0) t.Assign(z,random(n));
                else t.Add(z,random(t.Size(z)+1),random(3));
            } else {
                U at=random(n+1);
                if (random(3)==1 && n) {
                    U end=at+random(n+1-at);
                    t.Erase(at,end);
                    n-=end-at;
                } else {
                    U count=random(6);
                    t.Insert(at,count,random(n+1));
                    n+=count;
                }
            }
            if (k%7==6) t.Trace();
        }
        t.Resize(random(7));
        t.Trace();
        std::puts("");
    }
    Test::Limits();
    return 0;
}
} // namespace eventtest