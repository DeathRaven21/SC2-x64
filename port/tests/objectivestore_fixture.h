#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace objectivestore {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"objective storage %d\n",line);std::abort(); }
}
inline std::string Name(U id) {
    return std::string(id%3==0?"A long research objective name ":"Item ")+std::to_string(id);
}
inline void Target(int key,const char* name,U tag,bool active) {
    std::printf(" %d=%s/%u/%u",key,name,tag,active);
}
template<class Store> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):128;
    U rng=0xf73c9901u;
    auto random=[&]() { rng=rng*1664525u+1013904223u;return rng; };
    for (U i=0;i<trials;++i) {
        Store s(i);
        U count=i%37;
        std::printf("%u",i);
        for (U j=0;j<count;++j) {
            U at=i%5==0?j:i%5==1?0:random()%(j+1);
            s.Insert(at,j+1);
            int key=i%4==0?int(j):i%4==1?-int(j):int(random()%23)-11;
            s.Emplace(key,j+1);
        }
        s.Dump();
        s.Bounds(i%2?int(i%61)-30:int(i%15)-7);
        s.Trim(count?random()%count:0);
        s.Dump();
        U length=s.Size();
        if (length) {
            U first=i%6==0?0:i%6==1?length-1:random()%length;
            U end=first+1+random()%(length-first);
            s.Erase(first,end);
            s.Dump();
            while (s.Size()>2) {
                U index=random()%s.Size();
                s.Erase(index,index+1);
            }
            s.Dump();
        }
        if (i%3!=0) {
            s.Clear();
            s.Dump();
        }
        std::puts("");
    }
    Store::Limit();
    return 0;
}
} // namespace objectivestore
