#pragma once
#include "creation_site.h"

namespace cmdadjacency {
using namespace placement;
using sitetest::nUnits;

struct Actor {
    Vector3 p;
    float skirt[4];
    U id,layer;
    bool dead,building,mobile,enemy,shape;
};
struct Board : buildcheck::Board {
    Actor units[nUnits]{};
    explicit Board(U n) : buildcheck::Board(n) {
        for (U i=0;i<nUnits;++i) {
            auto& v=units[i];
            U f=Next();
            v.id=1+(i*11+n)%nUnits;
            v.p={8,0,8};
            v.layer=1;
            v.shape=true;
            if (i) {
                auto delta=[&] { return int(Next()%11)-5; };
                if (n%7==0) v.p.x+=i&1?2.f:-2.f;
                else {
                    v.p.x+=float(delta());
                    v.p.z+=float(delta());
                    if (i==1) {
                        v.p.x=10;v.p.z=8;
                        float offsets[]{0,.25f,.999f,1.f,-.25f,-1.f};
                        v.skirt[0]=offsets[n%6];
                        v.skirt[2]=2;
                    }
                    if (i==2) {
                        v.p.x=8;v.p.z=10;
                        v.skirt[1]=float(int(n%9)-4)*.25f;
                        v.skirt[3]=2;
                    }
                    if (i>=3) {
                        v.skirt[0]=float(delta())*.25f;
                        v.skirt[1]=float(delta())*.25f;
                        v.skirt[2]=float(Next()%17)*.25f;
                        v.skirt[3]=float(Next()%17)*.25f;
                        v.p.y=i%5==0?float(n%23):0.f;
                        v.mobile=f%5==1; v.enemy=f%7==2; v.shape=f%9!=0;
                        if (f&64) v.layer=8;
                    }
                }
                v.building=f%5==0;
            }
            v.dead=n%7 && (i ? f%11==0:n%29==0);
        }
    }
};

template<class Driver> int Run(U count) {
    auto d=std::make_unique<Driver>();
    d->Vectors();
    for (U n=0;n<count;++n) {
        Board b(n);
        d->Begin(b);
        Word(n);
        Word(d->Adjacent(0,nUnits));Word(d->Adjacent(nUnits,0));
        for (U i=1;i<nUnits;++i) {
            Word(d->Adjacent(0,i));Word(d->Adjacent(i,0));
        }
        d->Collect();
        U index=n%nUnits;
        for (float margin:{0.f,1.f,3.5f,8.f}) {
            Word(d->InMap(index,margin,false));
            Word(d->InMap(index,margin,true));
        }
        for (U flags=0;flags<8;++flags) Word(d->Platform(flags));
        std::puts("");
    }
    return 0;
}
} // namespace cmdadjacency
