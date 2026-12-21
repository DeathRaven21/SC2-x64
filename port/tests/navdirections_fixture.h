#pragma once
#include "navsolve_fixture.h"

namespace navwave {
template<class Driver> int DirectionsRun(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Search d(i);
        Cell start=Point(d.Next()%32-4,d.Next()%27-3);
        if (i%11==0) start={-1,-1};
        Driver world(d);
        Out(i);
        world.Solve(d);
        for (U k=0;k<4;++k) {
            auto p=Point(1+d.Next()%(width-2),1+d.Next()%(height-2));
            world.Lowest(p.z*width+p.x);
        }
        for (U pass=0;pass<3;++pass) {
            Cell a=d.origin,b=Point(a.x+width-1,a.z+height-1);
            if (pass) {
                a.x+=d.Next()%6;a.z+=d.Next()%4;
                b.x-=d.Next()%5;b.z-=d.Next()%4;
            }
            auto goal=d.goal;
            if (pass==2) goal={-1,-1};
            Out(pass);
            world.Build(a,b,goal,B(d.Next()),pass==0);
            world.Trace(start,2+d.Next()%27);
        }
        world.Name(i%22);
    }
    return 0;
}
} // namespace navwave
