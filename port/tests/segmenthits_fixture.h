#pragma once
#include "spatialhits_fixture.h"

namespace spatialhits {
struct Sphere { Point center; float radius; };
struct OBox { Point center,axis[3],extent; };

template<class Driver> int Segments(int argc,char** argv) {
    Driver game;
    U cases=argc>1 ? U(std::atoi(argv[1])) : 1024;
    floats::Random rng{0x83e740};
    for (U i=0;i<cases;++i) {
        auto f=[&] { return float(int(rng.Next()%65)-32)*.0625f; };
        auto position=[&] { return Point{32+f()*12,f(),32+f()*12}; };
        Point a=position(),b=position();
        if (i%7==0) b=a;
        if (i%7==1) { a={2,1,12}; b={62,1,12}; }
        if (i%7==2) { a={42,8,12}; b={42,-8,12}; }
        for (U j=0;j<count;++j) {
            float t=float(j)/count;
            Point p{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
            if (i%7!=1) {
                if (j%3==0) p=position();
                else if (j%3==1) p={p.x+f(),p.y+f(),p.z+f()};
            }
            float r=i%7==1 ? 1 : .125f*(1+rng.Next()%17);
            game.Update(j,p,r,{{p.x-r,p.y-r,p.z-r},{p.x+r,p.y+r,p.z+r}});
        }
        std::printf("%u ",i);
        game.Query(a,b,i%4 ? 0xf00u : rng.Next()&0xf00u);
    }
    game.Insert();
    return 0;
}
} // namespace spatialhits
