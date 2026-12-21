#pragma once
#include <algorithm>
#include "weaponassign_fixture.h"

namespace acquire {
using weaponassign::setup;
using weaponassign::Check;
using U=std::uint32_t;
using floats::Print;
struct Case {
    U state=0,current,desired,other,primary;
    bool enabled=true,unpack=false,hold=false,manual=false,stop=false,prefer=false;
    bool acquired=false,recheck=true,automatic=false,unique=false,ignorePrimary=false;
    bool orders=false,moving=false,projectile=false,candidate=false,hidden=false,parent=false,distant=false,directional=false;
    float interval=0;
    Case(U i,U bits) {
        static constexpr float seconds[]{-3,0,.1f,.10001f,.25f,1,3.14f,31,1.e30f};
        interval=seconds[i%9];
        current=bits%4;desired=(bits>>4)%4;other=(bits>>8)%4;primary=(bits>>10)%3;
        manual=bits&0x1000;moving=bits&0x2000;candidate=bits&0x4000;
        hidden=bits&0x8000;distant=bits&0x10000;directional=bits&0x20000;
        switch (i%22) {
        case 0: unpack=true;state=1u<<(bits&4?2:bits&8?8:7);break;
        case 1: enabled=false;break;
        case 2: stop=true;primary=1;break;
        case 3: prefer=true;primary=1;break;
        case 4: acquired=true;break;
        case 5: state=8;automatic=true;break;
        case 6: state=8;unpack=true;break;
        case 7: recheck=false;hold=true;break;
        case 8: hold=true;break;
        case 9: projectile=true;break;
        case 10: unique=true;break;
        case 11: ignorePrimary=true;primary=1;break;
        case 12: current=desired;break;
        case 13: desired=0;candidate=true;hidden=false;distant=false;break;
        case 14: desired=0;candidate=false;break;
        case 15: desired=0;parent=true;break;
        case 16: recheck=false;break;
        case 17: desired=3;distant=true;break;
        case 18: stop=prefer=true;break;
        case 19: orders=true;desired=0;current=0;candidate=true;hidden=false;distant=false;manual=false;automatic=true;break;
        }
    }
};

template<class T> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):2048;
    floats::Random rng{0x6968d0};
    T test;
    for (int i=0;i<n;++i) {
        Case s(i,rng.Next());
        test.Run(s);
        test.Events();
        std::putchar('\n');
    }
    test.Digest();
    return 0;
}
} // namespace acquire
