#include "navigation_agent.h"
#include "../navorder_fixture.h"

namespace navorder {
using namespace nav32;
struct Original {
    U objects[capacity][16]{};
    explicit Original(const Trial& d) {
        for (U i=0;i<d.n;++i) {
            auto& p=objects[i];auto& e=d.data[i];
            p[0]=i;p[2]=e.size;p[3]=e.x;p[4]=e.z;p[9]=e.gx;p[10]=e.gz;
        }
    }
    static U Size(const U* v) { return (v[1]-v[0])/4; }
    static void Dump(const U* v) {
        Out(Size(v));Out(v[0]?(Read(v[0]-4)-v[0])/4:0);
        for (U p=v[0];p!=v[1];p+=4) Id(Read(Read(p)));
        std::putchar('|');
    }
    void Grow(const Trial& d) {
        U v[2]{};
        Call(0xb39480,{0,0,0,0,P(v),d.n},{P(&d.fill)});
        Out(Size(v));
        for (U p=v[0];p!=v[1];p+=4) if (Read(p)!=d.fill) std::abort();
        Call(0xb394e0,{P(v)});
        Call(0xb39610,{0,0,0,0,P(v),d.initial});
        U seed=d.seed;
        for (U i=0;i<d.initial;++i) Write(v[0]+4*i,P(objects[i]));
        while (Size(v)<d.n) {
            auto old=Size(v);
            U add=1+(seed%9);
            if (add>d.n-old) add=d.n-old;
            seed=seed*1664525u+1013904223u;
            Call(0xb39b40,{P(v),0,add});
            for (U i=old;i<Size(v);++i) Write(v[0]+4*i,P(objects[i]));
            Out((Read(v[0]-4)-v[0])/4);
        }
        Dump(v);
        U extra=d.n+capacity;
        Call(0xb39bc0,{0,0,0,0,P(v),extra});
        Dump(v);
        Call(0xb39670,{P(v)});
    }
    void Sort(const Trial& d) {
        U make[]{0xb3b170,0xb3b4d0,0xb3b7f0,0xb3bb10,0xb3be30};
        U sort[]{0xb3b1b0,0xb3b510,0xb3b830,0xb3bb50,0xb3be70};
        for (U k=0;k<5;++k) {
            U v[2]{};
            bool agent=k==1 || k==2;
            Call(agent?0xb39610:0xb39510,{0,0,0,0,P(v),d.n});
            for (U i=0;i<d.n;++i) {
                if (Read(v[0]+4*i)) std::abort();
                Write(v[0]+4*i,P(objects[i]));
            }
            Call(make[k],{v[1]},{v[0],0});
            Dump(v);
            Call(sort[k],{v[1]},{v[0],0});
            Dump(v);
            Call(agent?0xb39670:0xb39570,{P(v)});
        }
    }
};
} // namespace navorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return navorder::Run<navorder::Original>(argc,argv);
}
