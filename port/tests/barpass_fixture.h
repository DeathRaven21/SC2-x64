#pragma once
#include "lifebars_fixture.h"

namespace barpass {
using lifebars::U;
using floats::Print;
constexpr unsigned Count=13;
struct Unit {
    U id=0,flags=0;
    bool dead=false,hidden=false,render=true,attached=false;
    U state=0;
    float health=0;
    gpg::Vector3 previous{},position{};
};
struct Sample {
    bool enabled=true,nis=true,force=false,showAttached=false,suppressText=false;
    int viewer=0,tick=0,hover=0;
    U ally[3]{1,3,4};
    float fraction=1,width=0,height=0,cutoff=0;
    gpg::Vector3 focus{};
    gpg::Vector4 scaled{};
    Unit units[Count];
};
template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0x96da81};
    int n=argc>1 ? std::atoi(argv[1]) : 1024;
    for (int i=0;i<n;++i) {
        Sample s;
        s.enabled=i%23!=1;
        s.nis=i%23!=2;
        s.force=i%3==1;
        s.showAttached=i%2==0;
        s.suppressText=i%7==4;
        s.viewer=i%13==7 ? -1 : i%3;
        s.tick=i;
        s.hover=i%Count;
        s.fraction=(i%17)*.0625f;
        s.width=(i%2)?1024:1377;
        s.height=(i%2)?768:737;
        s.focus={.25f,-1.5f,3};
        s.scaled={40,-10,50,20};
        s.cutoff=i%11==3 ? 195 : i%11==5 ? 194.999f : 200;
        for (unsigned j=0;j<Count;++j) {
            auto& u=s.units[j];
            u.id=((j%3)<<20)+j+1;
            u.flags=rng.Next()&8;
            if (j==1) u.flags|=0x20;
            if (j==2) u.dead=true;
            if (j==3) u.render=false;
            if (j==4) u.hidden=true;
            if (j==5 || j==12) u.state=37;
            if (j==6 || j==7) u.state=38;
            u.attached=j==7 || j==8 || (j==9 && i%5==0);
            u.health=float(rng.Next()%115);
            u.previous={-.8f+float(j)*.12f,float(j)*.02f,0};
            u.position=u.previous+gpg::Vector3{.03f,.04f,.1f};
        }
        Print(U(i));
        check(s);
        std::puts("");
    }
    return 0;
}
} // namespace barpass
