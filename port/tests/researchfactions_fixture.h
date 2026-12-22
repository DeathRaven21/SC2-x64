#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace researchfactions {
using U=std::uint32_t;
constexpr const char* controls[]{"g_faction","g_factionswitch","faction","faction_fsw"};
constexpr const char* names[]{"UEF","CYBRAN","ILLUMINATE","unknown"};
constexpr const char* blueprints[]{"UEF","Cybran","Illuminate","CYBRAN","", "custom_research_station","Illuminate"};
constexpr unsigned slots=sizeof blueprints/sizeof *blueprints;
struct Plan {
    int focus,faction,current;
    U owned,station;
};
inline void Print(U n,bool single,bool multiple,const char* name,bool dirty,
                  const std::string& a,const std::string& b) {
    std::printf("%u.%d%d.%s.%d.%s.%s ",n,single,multiple,name,dirty,a.c_str(),b.c_str());
}
inline void Chosen(bool ok,const char* name) { std::printf("%d:%s ",ok,name); }
template<class T> int Run(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        U k=i*1664525u+1013904223u;
        Plan p{i%13?int(i&1):-1,int(i%3),int((i/3)%4),k>>8,k>>19};
        if (i%7==0) p.station=0;
        if (i%17==0) p.owned=~0u;
        T t(p);
        std::printf("%u ",i);
        t.Update(0);
        for (int k=0;k<4;++k) t.Update(i&1?1:-1);
        t.LoseFocus();
        t.Update(i&1?-1:1);
        t.Target(false,i%(slots+1),0);
        t.Target(true,0,i%11?k&15:0);
        t.Target(false,slots,0);
        t.Target(true,0,0);
        std::puts("");
    }
    return 0;
}
} // namespace researchfactions
