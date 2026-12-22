#pragma once
#include "customaioptions_fixture.h"

namespace sceneactions {
using namespace customaioptions;
struct Case {
    U i;
    U Count() const { return i%17; }
    U Index(U n) const { return (n+3*i)%9; }
    U Key(U n) const {
        if (n==2 && (i&1)) return 0x80000000u;
        if (n==3 && (i&2)) return 0x7fffffffu;
        return (i*13+7*n)%11-5;
    }
    U Size(U n) const { return ((i/3)+n)%5; }
};
inline void Pair(const std::string& name,const std::string& arg) {
    Text(name);Text(arg);
}
inline void State(U size,U capacity) { std::printf(" [%u/%u]",size,capacity); }
template<class T> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Case t{i};
        T probe;
        std::printf("%u",i);
        for (U j=0;j<t.Count();++j) {
            U index=t.Index(j);
            probe.Insert(j?i%(j+1):0,index,j%2);
        }
        probe.Trace();
        for (U k=0;k<1+i%15;++k) probe.Add(t.Key(k),t.Size(k),t.Index(k));
        probe.Add(0,0,0);
        probe.Add(0,3,t.Index(i));
        probe.Repeat(0);
        probe.Dump();
        auto start=(i/3)%(probe.Groups()+1);
        auto last=(i*113)%(probe.Groups()+1);
        if (start>last) std::swap(start,last);
        probe.Erase(start,last);
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace sceneactions