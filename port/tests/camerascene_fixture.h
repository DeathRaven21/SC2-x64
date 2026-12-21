#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
constexpr U count=124;
constexpr U noArmy=255;
template<class Scene> void Updates(Scene& d,Trial t) {
    t.point={128,4,128};
    t.yaw=-.3f;
    t.tilt=1.37f;
    t.distance=96;
    t.lens=1;
    t.seconds=t.n%4==3 ? .5f : 0;
    d.Move(t);
    const bool many=t.n%8==1;
    for (U j=0;j<(many?count:20);++j) {
        const auto x=many ? 116+int(j%12)*2 : 20+int((j*31+t.n*7)%221);
        const auto z=many ? 120+int(j/12)*2 : 14+int((j*37+t.n*19)%235);
        Vector3 p=j<4 ? Vector3{125.f+j,6,128} : Vector3{float(x),6,float(z)};
        U owner=(j%9==3)?noArmy:(j%3==2 ? 1 : 0);
        bool unit=j<4 || j%5!=0;
        U mask=unit ? (j<4 || j%13 ? 0x100 : 0x200) : 0x800;
        d.Attach(j,owner,unit,(j%17==5),mask,{p-Vector3{1,2,1},p+Vector3{1,2,1}});
    }
    U army=t.n%3==2 ? ~0u : t.n%2;
    d.Frame(.125f,army,false);
    d.Frame(.2f,army,true);
    d.Frame(.03125f,army,true);
    d.Expire(0);
    d.Kill(1);
    d.Frame(.5f,army,true);
    d.Frame(.03125f,~0u,true);
    d.Frame(.25f,0,true);
    d.Range(72);
    d.Frame(.03125f,0,true);
    d.Frame(.75f,1,true);
}
} // namespace camfocus
