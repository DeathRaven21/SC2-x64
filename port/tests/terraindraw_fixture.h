#pragma once
#include "terrainview_fixture.h"

namespace terraingpu {
using namespace mapdata;
inline std::vector<U> calls;
inline U submissions,triangles;
inline bool drawing;
inline U stageWords[22][2];
inline U StageCount(U i,U trial) { return (trial+i)%3; }
inline void Bound(U id,U stage) { calls.insert(calls.end(),{20,id,stage}); }
inline void Sampler(U stage,U slot) { calls.insert(calls.end(),{21,stage,slot}); }
inline void Constant(U code,const void* data,U n) {
    calls.push_back(code);
    auto pos=calls.size();
    calls.resize(pos+n);
    std::memcpy(calls.data()+pos,data,n*4);
}
inline void Draw(U t,U low,U count,U indices,U start,U base) {
    Check(t==4 && count && indices && !(indices%3));
    ++submissions;
    triangles+=indices/3;
    calls.insert(calls.end(),{30,t,low,count,indices,start,base});
}
struct Light {
    U pad{};
    Vector3 position,direction;
    U spare{};
    float ramp{};
    U unused[4]{};
    float radius{};
    U tail[2]{};
    unsigned char pad2=0,enabled=1;
};
static_assert(offsetof(Light,radius)==0x34 && offsetof(Light,enabled)==0x41);
inline Light lights[2];
inline gpg::AxisAlignedBox boxes[2];
inline bool Has(U mask,U slot) { return (mask>>slot)&1; }

template<class Camera,class Scene>
void Draws(U trial,Scene& scene) {
    drawing=true;
    submissions=triangles=0;
    const float radius[]{1.e-7f,1.e-6f,28.f,120.f,620.f,1200.f,-8.f,307.f};
    for (U i=0;i<2;++i) {
        auto& light=lights[i];
        light.position={i?512.f:float((trial*37)%800+64),8,304};
        light.direction={float(i)*.25f,1,-.125f};
        light.ramp=i?.75f:.25f;
        light.radius=i?760.f:radius[trial%8];
        light.enabled=(trial+5*i)%7!=1;
        Vector3 ext{i?1050.f:256.f,120,768};
        boxes[i]={light.position-ext,light.position+ext};
    }
    scene.AddLights();
    Camera camera;
    for (U view=0;view<2;++view) {
        Vector3 center=view?lights[0].position:Vector3{512,0,512};
        if (!view) {
            camera.SetOrthographic(2304,2304,1,3500);
            camera.SetLookAt(center+Vector3{0,1100,0},center,{0,0,-1});
        } else {
            camera.SetFPS(16.f/9);
            camera.SetLookAt(center+Vector3{8,72,42},center,{0,1,0});
        }
        bool reflect=false;
        Print(U(scene.Cull(camera,center,view,reflect)));Print(U(reflect));
        for (U kind=0;kind<8;++kind) {
            const U mode=kind<4?(trial+kind+view*2)%6:kind+2;
            const U mask=(trial*29+kind*83+view*157)&255;
            calls.clear();
            scene.Render(camera,view,mode,kind<4?kind&1:trial&1,(kind>>1)&1,mask);
            Check(calls.size()>=20);
            Print(U(calls.size()));
            Print(Digest(calls.data(),calls.size()*4));
        }
    }
    std::printf("D%u/%u ",submissions,triangles);
    drawing=false;
}
} // namespace terraingpu
