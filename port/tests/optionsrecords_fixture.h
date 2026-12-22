#pragma once
#include "mainmenu_fixture.h"

namespace optionsrecords {
using mainmenu::Check;
using mainmenu::U;
constexpr auto script="function stored() return 5 end";
inline std::string Name(int i) {
    return std::string(i%3==1?"long option name ":"o")+std::to_string(i);
}
inline std::string Label(int i) { return "text "+std::to_string(i); }
inline void Item(const char* key,const char* name,int n,bool flag) {
    std::printf(" (%s/%s/%d/%d)",key,name,n,int(flag));
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        int count=7+i%6;
        for (int j=0;j<count;++j) {
            int pos=(i*3+j*7)%(j+1);
            probe.Insert((i+j)%3==0?j:pos,i+j,(i*17+j*3)%12);
        }
        probe.Dump();
        int start=i%count,end=start+(i/3)%(count-start+1);
        probe.Erase(start,end);
        probe.Dump();
        probe.Reset();
        std::puts("");
    }
    return 0;
}
} // namespace optionsrecords
