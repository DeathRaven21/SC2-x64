#pragma once
#include "scm_fixture.h"
#include <array>

namespace usermesh {
using namespace scmtest;
using floats::Bits;
struct Sample {
    inline static constexpr const char* paths[3]={"primary.scm","medium.scm","far.scm"};
    float start[7]={1,0,0,0,-.125f,.5f,8};
    float end[7]={.5f,.5f,-.5f,.5f,10,-2,3};
    float plane[4]{};
    float cutoff[3]={80,160,800};
    U tick=trial+1,set=trial%2;
    float fraction=0,scale=1;
    int force=-1,reduce=0;
    bool immune=false,hidden=false;
    Sample() {
        floats::Random rng{trial+0x9e1d60};
        fraction=(rng.Next()%17)/16.f;
        scale=(1+rng.Next()%17)/8.f;
        if (trial&1) for (int i=0;i<4;++i) end[i]=-end[i];
        hidden=trial%43==13;
        immune=trial%5==3;
        if (trial%11==0) force=int(rng.Next()%4);
        if (trial%3==1) reduce=int(rng.Next()%6)-2;
        if (trial%13==8) cutoff[rng.Next()%3]=0;
        if (trial%19==4) cutoff[1]=-1;
        static const float distances[]={0,35,79,80,80.25f,160,160.25f,294,800,812,816,817,820,824};
        if (trial%4==3) {
            plane[0]=.125f; plane[1]=-1.75f; plane[2]=4.5f;
        }
        plane[3]=distances[trial%14];
    }
    void GenerateLevel(U level) const {
        Generate(trial+level*79);
        // Exercise missing and case-mismatched names as well as repeated ones.
        if (level && trial%5==1) file[64]='J';
    }
    U Offset(U bone,U side,float* v) const {
        float x=side ? -.5f:.5f;
        float b[7]={.5f,x,-.5f,.5f,.125f*(bone+1),x,side?-2.f:0};
        std::memcpy(v,b,sizeof b);
        return 1u | ((bone+trial+side)%11 ? 2u:0) | ((bone+trial)%3 ? 8u:0);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])) : 1536;
    for (trial=0;trial<n;++trial) {
        Sample s;
        std::printf("%04u ",trial);
        Driver::Test(s);
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace usermesh
