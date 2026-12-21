#pragma once
#include "skirmres_fixture.h"
#include <algorithm>
#include <vector>

namespace expansion {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
struct Point { float x,y,z; };
struct Deposit { int x,z,x1,z1,type; };
constexpr Point own[]{{16,4,16},{48,5,16},{16,-3,48}},peers[]{{192,3,128},{144,5,188}};
constexpr const char* names[]{"INITIAL","Bay","West"};
constexpr Deposit ore[]{
    {94,94,98,98,1},{170,88,176,92,1},{85,135,87,137,1},{80,212,84,216,2},
    {196,155,198,157,1},{182,189,184,191,1},{143,164,145,166,1},{145,165,147,167,1}
};
constexpr Point previous{91,-7,62};
constexpr unsigned side=256;
inline void Show(Point p) { Value(Bits(p.x)); Value(Bits(p.y)); Value(Bits(p.z)); }
struct Trial {
    U i;
    U TeamCount() const { return 1+i%3; }
    bool Dead(U j) const { return j && ((i>>(j+2))&1); }
    bool Active(U j) const { return j==0 || i%4!=0 || (i/4)%3==j; }
    bool PeerActive(U j) const { return (i+2*j)%5!=0; }
    bool Brain(U j) const { return (i+3*j)%7!=0; }
    Point Start(U j) const { return !j ? own[0] : i%3==2 ? Point{240,4,240} : Point{245,4,10+230.f*(j-1)}; }
    float Range() const { return i%6==0 ? 50.f:i%7==0 ? 98.f:450.f; }
    int Score(U j) const { return i%4==1 ? 0:i%6==0 ? 10:((i+j*7)%5==1 ? 13:1); }
    U Ore() const { return i%9; }
    std::vector<Point> Points() const {
        std::vector<Point> v;
        const auto count=i%8==0 ? 44+i%15:i%17;
        for (U j=0;j<count;++j) {
            float x=90.f+(i*13+j*32+7*j*j)%131,z=84.f+(i*3+j*17+11*j*j)%139;
            v.push_back({x,float(j),z});
        }
        return v;
    }
};
template<class Driver>
int Cases(int argc,char** argv) {
    const U count=argc>1 ? std::atoi(argv[1]):128;
    for (U i=0;i<count;++i) {
        Trial t{i};
        Driver game{t};
        auto points=t.Points();
        for (auto p:{own[0],own[1],own[2],Point{32,0,32},peers[0],peers[1],Point{96,7,16},Point{240,3,240}}) {
            game.Nearest(p);
            if (i%13) game.Mark(0,p);
        }
        if (i%13) {
            game.Mark(7,{96,0,96});
            for (U j=0;j<points.size();++j) game.Mark(j%2 ? 7:0,points[j]);
            game.Mark(0,{96,0,96});
        }
        game.Markers();
        game.Sort(points,false,int(points.size()));
        game.Sort(points,true,int(points.size()));
        if (points.size()>32) {
            game.Sort(points,false,0);
            game.Sort(points,true,0);
        }
        game.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace expansion
