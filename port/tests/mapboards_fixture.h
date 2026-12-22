#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mapboards {
using U=unsigned;
inline U trial;
inline char keys[25][12];
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"map leaderboards %u %d\n",trial,line);std::abort(); }
}
inline U Maps() { return trial%12; }
inline U First() { return trial%5; }
inline U Last() { return 17+trial%8; }
inline U Group() { return trial%4; }
inline std::string Id(U n) { return "scene"+std::to_string(n%3); }
inline void Load(bool a,bool b) { std::printf(" load%d%d",a,b); }
inline void Search(const char* name,U order,U display) { std::printf(" %s.%u.%u",name,order,display); }
inline void State(U maps,U size,bool all,bool ready) { std::printf(" [%u.%u.%d.%d]",maps,size,all,ready); }

template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<25;++i) std::snprintf(keys[i],sizeof keys[i],"group%u",i%4);
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        Probe probe;
        probe.Show();
        probe.LoadMaps();
        probe.Show();
        for (U i=0;i<24;++i) {
            U index=(i*5+trial)%24;
            Check(probe.Add(index));
            if ((index+trial)%5==2) Check(!probe.Add(index));
        }
        probe.Show();
        for (U i=0;i<24;++i) if (i%2) probe.Mark(i);
        probe.Erase(First(),Last());
        probe.Show();
        for (U i=0;i<24;++i) if (i<First() || i>=Last()) probe.Mark(i);
        probe.Show();
        for (U i=0;i<Maps();++i) probe.CompleteMap(i);
        probe.Show();
        probe.Clear();
        probe.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace mapboards
