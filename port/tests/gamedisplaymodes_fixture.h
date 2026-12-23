#pragma once
#include "../include/gpg/Display.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace modeorder {
using U=std::uint32_t;
using Mode=gpg::gal::DisplayMode;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"display mode %u line %d\n",trial,line);std::abort(); }
}
inline void Print(Mode m) { std::printf(" %d,%d,%d",int(m.width),int(m.height),int(m.refresh)); }
inline void Report(const std::vector<Mode>& modes) {
    std::printf(" [%zu]",modes.size());
    for (auto mode:modes) Print(mode);
}
template<class T> int Run(int argc,char** argv) {
    T::Limits();
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        T values;
        U state=trial+41;
        auto next=[&]() { state=state*1664525+1013904223;return state>>16; };
        std::printf("%u ",trial);
        U n=trial%26;
        for (U i=0;i<n;++i) {
            Mode m{(next()%9)*320u,(next()%7)*240u,50+next()%5};
            if (trial%8==2) m={1920,1080,i};
            if (trial%8==3) m={1920,1080,n-i};
            if (trial%8==4) m={1920,1080,i%3};
            if (trial%8==5) m={U(-int(i)),i,~i};
            if (trial%8==6) m={1920,U(-int(i)),60};
            if (trial%8==7) m={1024,768,~i};
            std::putchar(values.Insert(m)?'+':'-');
            if (!(i%4)) Check(!values.Insert(m));
            values.Find(m);
            ++m.refresh;
            values.Find(m);
        }
        auto v=values.Ordered();
        Report(v);
        U start=next()%(v.size()+1);
        U end=start+next()%(v.size()-start+1);
        if (trial%7==0) { start=0;end=U(v.size()); }
        else if (trial%7==1) start=0;
        else if (trial%7==2) end=U(v.size());
        values.Erase(start,end);
        Report(values.Ordered());
        values.Insert({1024,768,60});
        Report(values.Ordered());
        std::putchar('\n');
    }
    return 0;
}
} // namespace modeorder
