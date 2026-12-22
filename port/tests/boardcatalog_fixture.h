#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace boardcatalog {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"board catalog %d\n",line);std::abort(); }
}
inline U trial=0;
inline const char* Language() {
    static std::string longName(179,'v');
    switch (trial%5) {
    case 0: return nullptr;
    case 1: return "english";
    case 2: return "";
    case 3: return longName.c_str();
    default: return "japanese";
    }
}
inline bool Enabled() { return trial%3!=0; }
inline U Maps() { return trial%4; }
inline std::string MapName(U n) { return (n?"test":"long_arena_local_map_")+std::to_string(n); }
inline void Load(bool a,bool b) {
    Check(!a && b);
    std::printf(" L%u",Maps());
}
inline void Search(const char* name,U order,U display) {
    std::printf(" [%s.%u.%u]",name,order,display);
}
inline void Table(std::vector<std::string>& names) {
    std::sort(names.begin(),names.end());
    std::printf(" T%u",U(names.size()));
    for (const auto& name:names) std::printf(" %s",name.c_str());
}
inline void State(bool before,bool marked,bool now) {
    std::printf(" S%u%u%u",before,marked,now);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):32;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        {
            Driver d;
            d.Show();
            if (trial%7!=3) d.RequestMaps();
            d.RequestAll(false);
            d.Show();
            d.RequestAll(true);
            d.Show();
            d.Clear();
            d.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace boardcatalog
