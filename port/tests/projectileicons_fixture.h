#pragma once
#include "projectileview_fixture.h"
#include "../include/gpg/Collision.h"

namespace projectileview {
constexpr U mapSize=64;
struct IconView : View {
    gpg::Plane planes[6]{{{-1,0,0},0},{{1,0,0},128},{{0,0,-1},0},
                         {{0,0,1},128},{{0,-1,0},0},{{0,1,0},64}};
    float distance,lod,elapsed,glowMin,glowMax,period;
    bool glow,yellow,fog;
    U mask,focus,allies[3],colors[3],w,h;
    U layers[Max];
    bool ignore[Max];
    float sizes[Max];
    int Cell(U army,U grid,U n) const {
        return int((n*31+army*7+grid*47)%11<3);
    }
};

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    floats::Random rng{0xa66200u};
    for (U i=0;i<n;++i) {
        IconView v{};
        v.count=i==0?1:i%5==1?Max:i%15+1;
        v.width=i%2?1024.f:1327.25f;
        v.height=i%3?768.f:480.f;
        v.w=1+i%19;
        v.h=3+i%13;
        v.distance=i%8==3?125.f:i%8==4?250.f:400.f;
        v.lod=250;
        v.elapsed=i%3 ? .0625f:.07f;
        v.glowMin=i%7==5?-.1f:.01f;
        v.glowMax=i%7==6?1.25f:.15f;
        v.period=i%17==6?0:i%4==2?2.f:.5f;
        v.fraction=float(rng.Next()%17)/16;
        v.enabled=i%5!=4;
        v.glow=i%4!=3;
        v.yellow=(i&1)==0;
        v.fog=i%5!=2;
        v.focus=i%4-1;
        v.mask=i%3?rng.Next():~0u;
        if (i%7==2) v.planes[0]={{-1,0,0},-16};
        if (i%7==4) v.planes[3]={{0,0,1},23};
        for (U j=0;j<3;++j) {
            v.allies[j]=(rng.Next()&7)|(1u<<j);
            v.colors[j]=rng.Next()|0xff000000u;
        }
        for (U j=0;j<v.count;++j) {
            auto& e=v.objects[j];
            e.id=0x10000000u+((j%3)<<20)+j+1;
            e.position={float(rng.Next()%400)/8,float(rng.Next()%50)/16,
                        float(rng.Next()%320)/8};
            e.previous={e.position.x-1,e.position.y+.25f,e.position.z+.5f};
            e.mesh=(i+j)%11!=2;
            e.icon=i==0 || (i+j)%3;
            e.dead=j && rng.Next()%5==1;
            v.layers[j]=1u<<((i+j)%5);
            v.sizes[j]=float(rng.Next()%37)/4;
            v.ignore[j]=(i+j)%5==1;
        }
        std::printf("projectiles %u ",i);
        Host host;
        host.Draw(v);
        std::puts("");
    }
    return 0;
}
} // namespace projectileview
