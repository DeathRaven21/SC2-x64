#pragma once
#include "path_search.h"

namespace navplacement {
using namespace pathsearch;
inline void Log(U x) { std::printf("%x,",x); }
inline void Put(float f) { Log(Bits(f)); }
struct Trial {
    Input q,alternate,regions;
    U which,heading,group,flags,active,skip;
    Cell cell,old;
    float x,z,y,angle,distance,direction[2];
    bool keep,region,place;
    explicit Trial(U i) : q(i),alternate(i+11),regions(i+17) {
        auto pick=[&] { return Point(q.Next()%(width-2)+1,q.Next()%(height-2)+1); };
        auto scalar=[&] { return float(int(q.Next()%801)-400)*.03125f; };
        cell=pick();
        old=i%7?pick():cell;
        if (!(i%23)) cell.x=0;
        x=cell.x+float(q.Next()%16)/16;
        z=cell.z+float(q.Next()%16)/16;
        y=scalar();
        angle=scalar();
        distance=i%3 ? scalar():5;
        float edge[]{-.66f,-.5f,-.33f,-0.f,0.f,.33f,.5f,.66f};
        for (auto& f:direction) f=i%5 ? scalar():edge[q.Next()%8];
        if (i%79==0) direction[0]=direction[1]=0;
        which=i%4;
        heading=(i/4)%4;
        group=(i/16)%5;
        flags=q.Next()&255;
        active=(i/13)%5;
        skip=q.Next()%16==0;
        keep=q.Next()%2;
        region=q.Next()%2;
        place=q.Next()%2;
        U k=cell.z*width+cell.x;
        if (i%3) q.cost[k]=alternate.cost[k]=254+(i%2);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):8192;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Trial t(i);
        Driver driver(t);
        driver.Run(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace navplacement
