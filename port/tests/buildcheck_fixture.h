#pragma once
#include "buildoccupancy_fixture.h"
#include <algorithm>
#include <array>

namespace buildcheck {
using namespace placement;
using B=std::uint8_t;
using Box=gpg::AxisAlignedBox;
constexpr U count=26;

struct Board : occupancy::Query {
    bool waterChecks=false;
    B costs[2][dim*dim]{};
    Pos origin{};
    explicit Board(U i) : Query(i) {
        waterChecks=(i&2)!=0;
        if (i%3) {
            restriction=int(i/4%4);
            mobile=0;
            variation=2;
            layers=int(1+Next()%15);
            active=false;
            blockX=-1;
            primary={2,2,15,0,0,-50,50};
            center=restriction==2 ? Center{6,6}:restriction==3 ? Center{10,9}:Center{8,8};
            std::fill_n(skirt,4,0);
            std::fill_n(heights,(dim+1)*(dim+1),256);
        }
        for (auto& layer:costs)
            for (auto& c:layer) c=B(Next()%16==0 ? 254+Next()%2:Next()%254);
        if (i%8==0) origin={std::int16_t(int(Next()%8)-4),std::int16_t(int(Next()%8)-4)};
    }
};
inline U Flags(U i,U j) { return ((i*7919+j*54011u)^(j*927731u+i*111979u))>>8; }
inline Vector3 Position(U i,U j) {
    U f=Flags(i,j);
    if (i%7==0) return {float(2+j%10),0,8};
    if (i%7==1) return {1,0,1};
    return {float(1+f%13)+.25f,float(int(f%7)-3),float(1+((f>>4)%14))+.5f};
}
inline Box Bounds(Vector3 p) {
    return {{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
}
inline Box QueryBox(U i) {
    if (!(i%5)) return {{-1,-1000,-1},{16,1000,16}};
    return {{2,float(int(i%7)-3),3},{11,float(int(i%7)-2),10}};
}
inline U Layer(U j) { return j==4 ? 0x200:0x100; }

template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Board b(i);
        Word(i);
        d.Begin(b,i);
        d.Mask(b);
        d.Query(QueryBox(i));
        d.Build(b);
        d.Path(b);
        std::puts("");
    }
    return 0;
}
} // namespace buildcheck
