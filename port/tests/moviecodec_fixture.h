#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace moviecodec {
using U=std::uint32_t;
inline U trial,step;
inline char source[256];
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie codec %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char op,U value=0) { std::printf("%c%u ",op,value); }
inline U WorkSize() { return 32+trial%195; }
inline void Error(const char* text,U a,U b) { std::printf("{%s}",text); Trace('a',a); Trace('b',b); }
inline int Header() { Trace('I',step); return step>trial%5 ? 1 : int(step%3)-1; }
inline unsigned Status() { Trace('Q',step); return trial%4==3 ? 7 : 2; }

template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<count;++trial) {
        T host;
        constexpr int alignments[]{0,1,2,3,4,5,7,8,16,24,32,64,257};
        host.CheckMemory(1+trial%113,alignments[trial%13]);
        host.Initialize();
        step=0;
        bool ok=host.Open((trial&1)!=0);
        Trace('O',ok);
        host.Close();
        host.Notification("sample",trial,~trial);
        if (trial%5==2) host.Initialize();
        host.Release();
        host.Release();
        std::puts("");
    }
    return 0;
}
} // namespace moviecodec
