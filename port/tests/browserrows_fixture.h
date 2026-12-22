#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace browserrows {
using U=unsigned;
inline U trial,translations;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"browser rows %u %d\n",trial,line);std::abort(); }
}
inline U Tab() { return trial%3; }
inline U Selected() { return (trial/3)%14-1; }
inline U Column() { return (trial+trial/8)%4; }
inline U Seed(U i) { return (trial+97*i)*0x9e3779b9u; }
inline U Scroll() { return (Seed(1)>>8)%8; }
inline int Width(U i) { return 33+int((Seed(i)>>20)%185); }
inline float Measure(const char* text) { return float(std::strlen(text))*6.5f; }
inline U Online() {
    constexpr U counts[]{0,7,403,0x80000000,0xffffffff};
    return counts[(trial/3)%5];
}
inline U Count(bool friends) { return friends?(Seed(0)>>23)%14:(Seed(2)>>12)%34; }
inline const char* Victory(U i) {
    const char* names[]{"demoralization","DEMORALIZATION","demoralization2",
                        "domination","DominationExtra","sandbox",""};
    return names[(Seed(i)>>23)%7];
}
inline const char* Map(U i) { return (Seed(i)>>19)%3?"known":"unknown"; }
inline std::string Title(U i) { return "example open game "+std::to_string(i); }
inline unsigned char Players(U i) { return static_cast<unsigned char>(Seed(i)>>24); }
inline bool Hidden(U i) { return (Seed(i)>>15)&1; }
inline bool Locked(U i) { return (Seed(i)>>17)&1; }
inline std::string Label(const char* group,const char* key) {
    ++translations;
    return std::string(group)+"/"+key;
}
constexpr const char* lua="function LOC(s) return 'translated:'..s end";
inline void Header(U selected,U servers,U friends,bool online,const std::string& players,
                   const std::string& status,const float* bounds) {
    U bits[4];
    std::memcpy(bits,bounds,16);
    std::printf("%u:%u:%d:%u:%u:%d:%s:%s",trial,translations,int(selected),servers,friends,
                online,players.c_str(),status.c_str());
    for (U x:bits) std::printf(" %08x",x);
}
inline void Row(U low,U high,U index,U visible,bool checked,const std::string& name,
                const std::string& map,const std::string& players,const std::string& type) {
    std::printf(" |%u/%u:%d:%x:%d:%s:%s:%s:%s",low,high,int(index),visible,checked,
                name.c_str(),map.c_str(),players.c_str(),type.c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        translations=0;
        Probe probe;
        for (bool friends:{false,true})
            for (U i=0;i<Count(friends);++i) probe.Add(friends,i);
        probe.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace browserrows