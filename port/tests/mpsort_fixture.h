#pragma once
#include "mainmenu_fixture.h"
#include "float_fixture.h"
#include <array>

namespace mpsort {
using mainmenu::U;
using mainmenu::Check;
using floats::FromBits;
using floats::Bits;
constexpr U maxRows=152;
struct Trial {
    U i;
    U Count() const { return i%maxRows; }
    bool Heap() const { return i%3==1; }
    U Slot() const { return i+143; }
    U Color() const { return i*1647895367u; }
    bool Flag() const { return i%3==0; }
    U Score() const {
        static constexpr U special[]{0,0x80000000,0xff800000,0x7f800000,0x7fcabcde,0x7fa12345,0xffa45678};
        return i%13<7?special[i%13]:Bits(float(int(i)-200)*.125f);
    }
    std::string Name(int j) const { return std::string((i*5+j*7)%38,char('a'+j)); }
    int Army() const { return int(i%12)-3; }
    int Team() const { return int(i%4); }
    U Value(U j) const { return Bits(float(int(i*73+j*41)-505)*.25f); }
    bool Detail(U j) const { return ((i/7)>>j)&1; }
    U Key(U j) const {
        U v=(i*0x91a673d5u+j*0x4cb8a8d1u)^(j*j*0xc52aa23u);
        switch ((i/maxRows)%6) {
        case 0:return Bits(float((v>>16)%7));
        case 1:return Bits(float(j));
        case 2:return Bits(-float(j));
        case 3:return Bits(float(int(v%240993)-100000)/13.f);
        case 4:return (v&1u)<<31;
        default:return j%6==1 ? 0x7fc00000u : Bits(float(int(v%8)-3));
        }
    }
};
inline constexpr const char* counters[]{"a","A long counter name on the heap","c"};
inline void Dump(U slot,const std::string& name,bool played,U color,const std::string& faction,
                 const std::string& flag,int army,U score,int team,bool same) {
    std::printf("%u:%s:%u:%08x:%s:%s:%d:%08x:%d:%u",slot,name.c_str(),played,color,
                faction.c_str(),flag.c_str(),army,score,team,same);
}
template<class F>
int Run(int argc,char** argv,F play) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        play(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace mpsort
