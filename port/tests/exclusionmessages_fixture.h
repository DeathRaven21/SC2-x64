#pragma once
#include "mainmenu_fixture.h"

namespace exclusionmessages {
using mainmenu::Check;
using mainmenu::U;
inline void Item(const char* key) { std::printf(" [%s]",key?key:""); }
inline void Next(const char* key) { std::printf(" >%s",key?key:"end"); }
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Probe log(i);
        U seed=i+9684;
        auto pick=[&](U n) { seed=seed*1664525u+1013904223u;return (seed>>8)%n; };
        for (U j=0;j<i%37;++j) {
            U index=pick(20);
            std::string msg=index<2?"":(index%2?"A long translated message ":"a")+std::to_string(index);
            std::printf(" %d",int(log.Add(index==0?nullptr:msg.c_str())));
            if (j%5==0) Check(!log.Add(msg.c_str()));
        }
        log.Dump();
        if (log.Size()) log.EraseOne(pick(log.Size()));
        U start=pick(log.Size()+1);
        log.Erase(start,start+pick(log.Size()-start+1));
        log.Dump();
        if (i%3==1) log.Erase(0,log.Size());
        std::puts("");
    }
    return 0;
}
} // namespace exclusionmessages
