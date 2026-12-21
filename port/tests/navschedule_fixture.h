#pragma once
#include "navwave_fixture.h"
#include <algorithm>
#include <vector>

namespace navschedule {
using namespace navwave;
struct Order {
    Cell start,goal;
    U radius;
    B flags;
};
constexpr U slots=14;
struct Scene {
    unsigned w,h;
    std::vector<B> costs;
    Order orders[slots];
    U initial,drop,seed;
    bool priority,reuse;
    U Next() { seed=1664525*seed+1013904223;return seed>>8; }
    explicit Scene(U i) : seed(0xb4d9c0+7919*i) {
        bool large=i>=2048;
        w=large?169:width;
        h=large?159:height;
        costs.resize(w*h);
        priority=i%7==1;
        reuse=i%5!=0;
        initial=large || i%4==0?12:1+Next()%8;
        drop=Next();
        for (U j=0;j<w*h;++j) {
            U v=Next();
            bool edge=j%w==0 || j%w==w-1 || j<w || j>=w*(h-1);
            costs[j]=edge?255:i%5==0?1:i%5==1?3:v%9==0?254:1+v%8;
        }
        for (auto& r:orders) {
            r.start=Point(2+Next()%(width-4),2+Next()%(height-4));
            r.goal=i%3?Point(7+Next()%8,6+Next()%7):Point(12,10);
            if (large) {
                r.start=Point(w-4-Next()%18,h-4-Next()%19);
                if (Next()%3==0) r.goal.x+=60;
            }
            costs[r.start.z*w+r.start.x]=costs[r.goal.z*w+r.goal.x]=i%5?3:1;
            r.radius=Next()%7;
            r.flags=B((Next()%5==0?128:0) | (priority && Next()%8==0?32:0));
        }
    }
};
inline void DumpGrid(const B* bytes,U n) {
    Out(n);
    std::vector<B> v(n);
    // Scratch bits 5 and 6 are unspecified when the game allocates bytes.
    for (U i=0;i<n;++i) v[i]=bytes[i]&0x9f;
    std::fwrite(v.data(),1,n,stdout);
}
template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Out(i);
        Scene d(i);
        Driver world(d);
        for (U j=0;j<d.initial;++j) world.Add(j,d.orders[j]);
        for (U t=0;t<15;++t) {
            if (t==3) for (U j=0;j<d.initial;++j) if (d.drop>>j&1) world.Drop(j);
            if (t==5) for (U j=d.initial;j<slots;++j) world.Add(j,d.orders[j]);
            if (t==9) world.Priority(!d.priority);
            if (t==11) world.Priority(true);
            world.Tick(t);
            if (t%2) world.Tick(t);
            world.Dump(t==4 || t==14);
        }
        for (U j=0;j<slots;++j) world.Drop(j);
        world.Tick(15);
        world.Dump(false);
    }
    return 0;
}
} // namespace navschedule
