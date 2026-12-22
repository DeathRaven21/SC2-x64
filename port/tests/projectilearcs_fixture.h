#pragma once
#include "projectileview_fixture.h"

namespace projectileview {
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    floats::Random rng{0xa642c0u};
    for (U i=0;i<n;++i) {
        View v{};
        v.count=i==0?1:i%9==1?Max:i%6+1;
        v.width=i%2?1024.f:1327.25f;
        v.height=i%3?768.f:731.875f;
        v.halfWidth=static_cast<float>(int(i%21)-3)*.5f;
        v.interval=i==0?0:int(i%7)-1;
        v.color=rng.Next();
        Host host;
        U steps=i==0?263:10;
        for (U t=0;t<steps;++t) {
            v.fraction=float(rng.Next()%17)/16;
            v.enabled=i==0 || t!=5;
            for (U j=0;j<v.count;++j) {
                auto& e=v.objects[j];
                e.id=0x10000000u+((j%3)<<20)+j+1;
                e.previous=e.position;
                e.position={float(rng.Next()%400)/8,float(rng.Next()%50)/16,
                            float(rng.Next()%320)/8};
                if (!t) e.previous=e.position;
                e.mesh=!j || (i+t+j)%11!=2;
                e.icon=!j || (t!=8 && (j+t)%19);
                e.dead=rng.Next()%4==1;
                e.fade=j%3==1 ? float(rng.Next()%120):0;
                if (v.count==Max) {
                    e.mesh=true;
                    e.icon=t!=8;
                }
            }
            std::printf("frame %u %u ",i,t);
            host.Step(v);
            std::puts("");
        }
    }
    return 0;
}
} // namespace projectileview
