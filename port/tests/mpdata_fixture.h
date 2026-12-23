#pragma once
#include "float_fixture.h"
#include "mainmenu_fixture.h"

namespace mpdata {
using mainmenu::Check;
using mainmenu::U;
using floats::Bits;
constexpr U count=8;
struct Trial {
    U i;
    bool World(U pass) const { return (i+pass)%13!=0; }
    U Armies(U pass) const { return (i+7*pass)%9; }
    bool Pad() const { return i&1; }
    U Focus(U pass) const { auto n=Armies(pass);return n && i%6?(i*3+pass)%n:~0u; }
    bool Seed(U j) const { return ((i*389u)>>j)&1; }
    float Score(U j) const { return float((i+19*j)%5); }
    bool Alive(U pass,U j) const { return ((i*937u+pass)>>j)&1; }
    U Enemies(U pass,U j) const { return (i+j*43u+pass*701u)&255; }
    bool Exists(U j) const { return (i+j)%5; }
    U Player(U j) const { return i*133u+j*3+11; }
    int Team(U j) const { return int((i*72u+j*5)%7)-1; }
    bool Scores(U pass,U j) const { return !pass || (((i*139u)>>j)&1); }
    int Index(U pass,U j) const { return pass ? int(j):int(j)-(i%5==0); }
    float Value(U pass,U j) const { return (int(i+j*17u)-int(pass*71u))*.125f; }
};
inline const char* Label(U pass) { return pass?"Revised after final client sync":"Initial"; }
inline bool Rating() { std::printf(" rating");return false; }
inline void Status(bool filled,bool won,U last,U rows,U maps) {
    std::printf(" [%u%u:%u,%u,%u]",filled,won,last,rows,maps);
}
inline void Player(int index,U id,int team,U score,bool hasData) {
    std::printf(" p%d=%u/%d/%08x/%u",index,id,team,score,hasData);
}
template<class Platform>
int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Platform p(Trial{i});
        std::printf("%u",i);
        p.Refresh(0);
        p.Refresh(1);
        std::puts("");
    }
    return 0;
}
} // namespace mpdata
