#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>

namespace sceneentries {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"sceneentries %d\n",line);std::abort(); }
}
inline std::string Name(U i) {
    if (i%5==0) return "";
    return (i%2?"Long shared alias ":"#")+std::to_string(i%7);
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Probe probe;
        const U size=i%37;
        for (U j=0;j<size;++j) {
            const U at=i%3==1?0:(i+17*j)%(j+1);
            probe.Insert(j,i%3==0 && j%3!=0?j:at,j%4==1,(i+j)%2);
        }
        probe.Dump();
        for (U j=0;j<7;++j) {
            U item=(j*11+i)%(size+2);
            probe.Move(item,(i+j)&1);
            probe.Lookup(Name((i+j)%13).c_str());
        }
        probe.Lookup("LONG SHARED ALIAS 1");
        probe.Dump();
        const U first=size?i*7%size:0;
        if (size && i%2) probe.Erase(first,first+1,true);
        else probe.Erase(first,first+i%(size-first+1),false);
        probe.Dump();
        probe.Lookup(Name(i%13).c_str());
        probe.Clear();
        probe.Dump();
        probe.Insert(39,0,false,true);
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace sceneentries