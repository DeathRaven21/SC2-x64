#pragma once
#include "scm_fixture.h"
#include "../include/gpg/Collision.h"
#include <array>

namespace unitvisibility {
using namespace scmtest;
using floats::Bits;

struct Model {
    float start[7],end[7];
    float scale;
    gpg::Vector3 cull;
    U color;
    bool hidden=false;
};
struct Sample {
    U pass=trial%3==0?2:1;
    bool reflect=trial%9!=0;
    float cutoff=trial%17==8 ? 0.f : float(48+16*(trial%6));
    int planes=trial%5==4?0:6;
    gpg::Plane clip[6];
    gpg::Vector3 direction;
    gpg::Vector4 scaled;
    std::vector<Model> models;
    explicit Sample() {
        floats::Random rng{trial+0x9e1c40};
        float x=float(rng.Next()%56),z=float(rng.Next()%36);
        clip[0]={{-1,0,0},-x};
        clip[1]={{1,0,0},x+72};
        clip[2]={{0,-1,0},5};
        clip[3]={{0,1,0},8};
        clip[4]={{0,0,-1},-z};
        clip[5]={{0,0,1},z+83};
        direction={trial&2 ? .5f:-.5f,trial&4 ? 1.f:-1.f,trial&8 ? .5f:-.5f};
        scaled={direction.x,direction.y,direction.z,48.f};
        if (trial%7==1) scaled={0,0,0,cutoff+16};
        if (trial%7==2) scaled={0,0,0,24};
        U count=trial%17==3 ? 144 : (rng.Next()%50);
        models.reserve(count);
        for (U i=0;i<count;++i) {
            auto& m=models.emplace_back();
            float x=float(rng.Next()%164)-16,y=float(rng.Next()%25)-12,z=float(rng.Next()%164)-16;
            float a[7]={1,0,0,0,x,y,z},b[7]={.5f,.5f,-.5f,.5f,x+3,y+1,z-8};
            std::memcpy(m.start,a,28);
            std::memcpy(m.end,i%3==0?a:b,28);
            m.scale=(rng.Next()%17+1)/8.f;
            m.cull={.5f+(rng.Next()%7)*.5f,.25f+(rng.Next()%9)*.25f,1.f+(rng.Next()%6)*.5f};
            if (i%6==4) m.cull={1,1,1};
            m.color=rng.Next()%4;
            m.hidden=i%19==8;
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (trial=0;trial<count;++trial) {
        Sample s;
        std::printf("%04u",trial);
        Driver::Test(s);
        std::puts("");
    }
    return 0;
}
} // namespace unitvisibility
