#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace pathoccupancy {
using U=std::uint32_t;
using B=std::uint8_t;
using gpg::Vector3;
using floats::Print;
struct Box { Vector3 center,axis[3],extent; };
struct Actor {
    U id=0,state=0,rank=0,leader=0,layer=1;
    B x=1,z=1,flags=0;
    bool naval=false,air=false,guard=false,dead=false,destroyed=false,mobile=true;
    bool attached=false,moving=false,transport=false,related=false,build=false;
    float score=0;
    Vector3 p{};
    float q[4]{1,0,0,0};
};
struct Sample {
    Actor a[2];
    bool same=false,enemy=false;
    U shape;
    Box box;
    Vector3 target;
    Sample(U i,floats::Random& r) {
        auto rand=[&](unsigned n) { return r.Next()%n; };
        auto& m=a[0]; auto& b=a[1];
        m.id=2+rand(900);b.id=901+rand(2000);
        m.p={7.5f,2,7.5f};b.p={7.75f,2,8};
        target={7.5f+.25f*rand(4),1,7.5f+.25f*rand(4)};
        shape=rand(3);
        for (auto& u:a) {
            float yaw=(int(rand(18))-9)*.18f;
            u.q[0]=std::cos(yaw);u.q[2]=std::sin(yaw);
        }
        switch (i%24) {
            case 0: b.p=m.p;break;
            case 1: m.state=2;break;
            case 2: b.state=64;m.related=true;break;
            case 3: m.state=64;b.related=true;break;
            case 4: b.state=m.state=128;b.build=i&64;break;
            case 5: m.state=128;break;
            case 6: b.guard=true;break;
            case 7: m.guard=true;break;
            case 8: m.naval=true;break;
            case 9: b.naval=true;break;
            case 10: m.air=true;break;
            case 11: b.air=true;break;
            case 12: b.dead=true;break;
            case 13: b.destroyed=true;break;
            case 14: b.mobile=false;break;
            case 15: b.moving=true;break;
            case 16: b.state=1<<14;break;
            case 17: m.flags=1;b.flags=B(rand(4));break;
            case 18: b.attached=true;enemy=i&32;b.transport=i&64;break;
            case 19: b.layer=1<<rand(5);m.layer=1<<rand(5);break;
            case 20: same=true;b.leader=m.leader=1+rand(2);break;
            case 21: same=true;m.rank=rand(3);b.rank=rand(3);b.score=2;break;
            case 22: same=true;m.state=8;b.state=4;break;
            default: m.layer=b.layer=8;break;
        }
        if (i%48>=24) {
            for (auto& u:a) {
                u.x=B(1+rand(4));u.z=B(1+rand(4));
                u.score=float(rand(11))*.25f;
                if (rand(4)==0) u.state|=4;
            }
            b.p.x=6.5f+float(rand(24))*.125f;
            b.p.z=6.5f+float(rand(24))*.125f;
            shape=1+rand(2);
        }
        box={b.p,{{1,0,0},{0,1,0},{0,0,1}},{.125f+.25f*rand(4),1,.25f+.25f*rand(3)}};
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver driver;
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random r{0x83d230};
    for (U i=0;i<n;++i) {
        Sample sample(i,r);
        Print(i);
        driver.Run(sample);
        std::putchar('\n');
    }
    return 0;
}
} // namespace pathoccupancy