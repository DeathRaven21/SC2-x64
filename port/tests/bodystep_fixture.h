#pragma once
#include "physbody_fixture.h"

namespace bodystep {
using namespace physbody;
struct Input : Trial {
    float gravity[3],density,dt;
    float force[3],torque[3],impulse[3],point[3],newParams[10];
    explicit Input(U i) : Trial(i) {
        U seed=i*7919u+0x785db0u;
        auto next=[&](){ seed=seed*1103515245u+12345;return seed>>9; };
        auto value=[&](){ return (int(next()%2049)-1024)*.0078125f; };
        for (int j=0;j<3;++j) {
            force[j]=value();torque[j]=value();impulse[j]=value();point[j]=value();
            gravity[j]=i%3 ? 0.f:value();
        }
        gravity[1]=i%13==2 ? 0:i%11==3 ? value():-4.9f;
        density=i%4==0 ? .988f:i%4==1 ? 0:float(next()%320)*.1f;
        dt=i%7==0 ? .1f:i%7==1 ? 0.f:float(next()%127+1)*.0078125f;
        params[1]=float(next()%128+1)*.125f;
        params[2]=float(next()%49+1)*.125f;
        params[3]=float(next()%64+1)*.125f;
        if (i%17==1) for (auto& n:angular) n=0;
        if (i%17==3) angular[0]=angular[1]=angular[2]=1.e-7f;
        for (auto& v:newParams) v=value();
        if (i%8==0) newParams[0]=0;
    }
};
template<class Body> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Input t(i);
        std::printf("%u",i);
        Body body(t);
        body.Axis(t);
        body.Linear(t);body.Trace();
        body.Angular(t);body.Trace();
        body.Forces(t);body.Trace();
        body.World(t);body.Trace();
        body.Local(t);body.Trace();
        body.Fall(t);body.Trace();
        body.Tumble(t);body.Trace();
        body.Ballistic(t);body.Trace();
        body.Parameters(t);
        body.World(t);body.Trace();
        body.Local(t);body.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace bodystep
