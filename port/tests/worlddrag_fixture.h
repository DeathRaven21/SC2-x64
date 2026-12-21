#pragma once
#include "worldclick_fixture.h"
#include <cstring>

namespace worldselect {
struct DragPlan : ClickPlan {
    explicit DragPlan(U i) : ClickPlan(i) {
        for (U j=0;j<3;++j) {
            units[j].category=j;
            units[j].move=(i+4*j)%11;
        }
    }
    bool Visual(U j) const { return (n+5*j)%8!=3; }
    int Priority(U j) const { return int((n*(j+1)+5*j)%6)-1; }
    float Scale(U j,U axis) const { return 0.25f+0.5f*((n+5*j+3*axis)%8); }
    void Box(float* p,U j) const {
        float a=(n+j)%3==0?0.6f:1.f,b=a==1.f?0:0.8f;
        float box[15]{49.f+20*j,1,26, a,0,b, 0,1,0, -b,0,a, 1.f,1.5f,2.f};
        std::memcpy(p,box,sizeof box);
    }
};
struct Pixel { float x,y; };
inline U AsBits(float f) { U v;std::memcpy(&v,&f,4);return v; }
template<class Camera>
void SetCamera(Camera& camera,U n) {
    camera.SetViewport({0,0},{800,600});
    camera.SetOrthographic(100,75,1,256);
    camera.SetLookAt({69,60,(n&1)?45.f:26.f},{69,0,26},{0,0,-1});
}
template<class Driver,class Rules> void Drags(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        DragPlan plan(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(plan);
        d.Begin(plan);
        d.Init(plan);
        d.Target(i%4);
        Pixel a{20.f+float(i%5),32},b{775,571};
        if (i&1) std::swap(a,b);
        d.BeginDrag(a);
        d.Update({a.x+4,a.y});
        d.Update({a.x+4,a.y+0.0015f});
        d.Update({a.x,a.y-4.0002f});
        d.Update(b);
        d.BeginDrag(a);                                                        // supersede a captured drag
        d.Update(b);
        d.Cancel();
        d.BeginDrag(a);
        d.Release({a.x+4,a.y},i&3);
        for (U j=0;j<5;++j) {
            Pixel mid{float(130+((i*29+j*61)%560)),float(260+(i*19)%80)};
            d.BeginDrag(a);
            d.Update(j<3?b:mid);
            d.Release(j<3?b:mid,j==1 || j==2 || j==4 ? 1:0);
        }
        d.BeginDrag(a);
        d.Update(b);
        d.Release({a.x+1,a.y+1},i&3);                                       // threshold remains latched
        d.BeginDrag(a);
        d.Release(b,i&1);                                                     // no intervening motion
        d.Pad((i&1)!=0);
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
