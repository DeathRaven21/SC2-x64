#pragma once
#include "buildtemplate_fixture.h"

namespace templategen {
using buildtemplate::U;
using buildtemplate::Point;
using buildtemplate::Check;
using buildtemplate::Row;
using buildtemplate::Summary;
constexpr U limit=51;
constexpr const char* generate="DebugGenerateBuildTemplateFromSelection";
constexpr const char* clear="DebugClearBuildTemplates";
constexpr char setup[]="function LOC(s) return 'hud '..s end";
inline void Print(const char* s) { std::printf(" [%s]",s); }
struct Item {
    std::string name;
    U index,x,z,movement;
    bool dead;
    Point point;
    float skirt[4];
    Item(U n,U k) {
        U seed=n*11117u+k*7919u;
        name=buildtemplate::Item(n,k).name;
        index=n%3 ? seed%11 : seed*0xe3ae729b;
        x=1+seed%9;
        z=1+(seed/7)%10;
        movement=n%13==0?1+k%9:(n%4==1?0:seed%3==0?10:seed%11);
        dead=n%19==0 || seed%17==0;
        point={float(int(seed%7913)-1400)*.125f,float(k+1),float(int(seed%9001)-1203)*.25f};
        if (n%31==3) point.x+=15000.f;
        skirt[0]=-.125f*(k%7);
        skirt[1]=-.25f*(k%5);
        skirt[2]=k%3?float(x)+.25f:0;
        skirt[3]=k%4?float(z)+.5f:0;
    }
};
template<class Runner> int Run(int n) {
    Runner h;
    for (U i=0;i<U(n);++i) {
        const U count=i%(limit+1);
        std::printf("%u",i);
        h.Begin(i%23!=1);
        for (U k=0;k<count;++k) h.Add(k,Item(i,k));
        h.Execute(generate);
        if (i%5==0) h.Execute(generate);
        h.Execute(clear);
        h.Release(count);
    }
    return 0;
}
} // namespace templategen
