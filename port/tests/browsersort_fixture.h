#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace browsersort {
using U=unsigned;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"browser sort %u %d\n",trial,line);std::abort(); }
}
inline U Method() { return trial/4%6; }
inline U Column() { return trial%4; }
inline U Previous() { return trial/24%4; }
inline bool Up(U i) { return ((trial*0x9e3779b9u)>>(i+15))&1; }
inline U Tab() { return trial/24%3; }
inline U Count() {
    constexpr U values[]{0,1,2,5,12,13,31,32,33,40,41,42,54,77,48,36,16};
    return values[(trial+trial/24)%17];
}
inline U Seed(U i) { return (i+trial*97)*0xf0a16b97u; }
inline std::string Name(U i) {
    const char* names[]{"lime","ZZ Top","Ace","","aCE","a longer display title","zZ top","ACe 2"};
    return names[(Seed(i)>>19)%8];
}
inline const char* Map(U i) {
    const char* names[]{"short","map1","map2","missing","a longer map id","map3",""};
    return names[(Seed(i)>>11)%7];
}
inline const char* Victory(U i) {
    const char* names[]{"demoralization","Demoralization","crush","kill",""};
    return names[(Seed(i)>>7)%5];
}
inline unsigned char Players(U i) { return static_cast<unsigned char>((Seed(i)>>22)%5*60); }
inline U Bits(U i) { return 0x7f800101u+i; }
constexpr const char* keys[]{"short","map1","map2","a longer map id","map3"};
constexpr const char* labels[]{"Zephyr","Zen Garden","zen garden","the island with a very long name",""};
inline void View(U visible,const std::string& image,U size,U capacity) {
    std::printf(" %u:%s:%u.%u",visible,image.c_str(),size,capacity);
}
inline void Item(U id,const char* name,const char* map,const char* victory,U players,U bits) {
    Check(name==Name(id) && !std::strcmp(Map(id),map) && !std::strcmp(Victory(id),victory));
    Check(players==Players(id) && bits==(Bits(id)|0x400000));
    std::printf(" %u",id);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe probe;
        for (U i=0;i<Count();++i) probe.Add(i);
        probe.Sort();
        probe.Show();
        if (Count()>2 && Method()==5) {
            probe.Shift();
            probe.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace browsersort