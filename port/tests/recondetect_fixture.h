#pragma once
#include <cstdio>
#include <cstdlib>

namespace recondetect {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Request {
    U id,decoy,mask;
    void Show() const { std::printf(" %u.%u.%x",id,decoy,mask); }
};

template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        const U n=i%14;
        std::printf("%u",i);
        Host h(i&1 ? 40:0);
        for (U j=0;j<n;++j) {
            U key=(i+j*5)*0x5f3123adu;
            h.Append({key%9,(key>>9)&1,key});
        }
        h.Show();
        for (U k=0;k<7;++k) {
            U size=n+k;
            U at=k==1 ? 0:k==0 ? size:(k+i/5)%(size+1);
            if (!size) h.Append({i%9,0,i});
            else h.Insert(at,(i+size*6)%size);
            h.Show();
        }
        std::puts("");
    }
    return 0;
}
} // namespace recondetect
