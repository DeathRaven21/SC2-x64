#pragma once
#include "skirmres_fixture.h"

namespace skirmdeposits {
using skirmres::U;
using skirmres::Value;
using skirmres::Bits;
constexpr U N=10;
struct Point { float x,y,z; };
struct Deposit { int x,z,x1,z1,type; };
constexpr Deposit Deposits[]{
    {2,4,6,8,1},{9,13,12,16,1},{12,12,16,16,1},{16,16,20,20,2},
    {19,18,22,21,1},{24,21,28,26,1},{25,20,26,22,1},{32,32,36,36,1},
    {48,8,52,12,1},{8,32,12,36,1},{57,58,58,60,2},{5,8,9,12,1}
};
struct Trial {
    U i;
    Point Position() const { return i&1 ? Point{12,-8,12}:Point{24,12,24}; }
    Point Initial() const { return {18,8,18}; }
    float Radius() const { return float((i%17)*4); }
    float InitialRadius() const { return i%5==0 ? 0:i%3==0 ? 18:49; }
    bool HasInitial() const { return i&2; }
    bool HasGrid() const { return i%13!=3; }
    unsigned char Cell(U x,U z) const {
        return i%11==0 ? 255:((i%3==0 && x>26) || (i%7==0 && z<14)) ? 2:1;
    }
    Point UnitPosition(U j) const {
        auto& d=Deposits[(i+5*j)%12];
        return {(d.x+d.x1)*.5f,float(j),(d.z+d.z1)*.5f};
    }
    U Army(U j) const { return ((i+j*3)%7)%4; }
    template<class T> void Setup(T& f) const {
        for (U z=0;z<64;++z) for (U x=0;x<64;++x) f.cells[x+z*64]=Cell(x,z);
        f.Marker(0,Position());
        if (i&4) f.Marker(0,{33,4,34});
        if (i&8) f.Marker(7,Initial());
        if (i&16) f.Marker(7,{21,25,18});
        if (i%5==0) f.Marker(7,{5,3,7});
        for (U j=0;j<N;++j) f.Add(j,UnitPosition(j),Army(j),((j+i)%5)==0,j%6!=3);
    }
};
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Trial d{i};
        T f(d);
        d.Setup(f);
        f.Scan();
        f.Dump();
        f.Refresh();
        f.Dump();
        f.Change();
        f.Refresh();
        f.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace skirmdeposits
