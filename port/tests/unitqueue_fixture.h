#pragma once
#include "scm_fixture.h"
#include <array>

namespace unitqueue {
using namespace scmtest;
using floats::Bits;
inline constexpr int64_t Seconds=1700000210;
inline constexpr U Ticks=79424;
struct Material {
    int order;
    bool reflection;
};
struct Model {
    float root[7],scale;
    bool animated;
    U lod;
    int set;
    U first,second;
};
struct Light {
    float center[3],dir[3];
    float radius;
    U index;
    bool enabled;
    float bounds[6];
};
struct Sample {
    std::array<Material,6> materials;
    std::vector<Model> models;
    std::vector<Light> lights;
    U pass=trial%4<2?0:trial%4-1;
    float water=float(int(trial%9)-4);
    Sample() {
        floats::Random rng{trial*1777+0x9e1d60};
        for (auto& v:materials) {
            v.order=int(rng.Next()%3)-1;
            v.reflection=(rng.Next()&1)!=0;
        }
        U palette[]={0xff00ffffu,0u,0xff002010u,0x7fffffffu};
        U n=trial%16==0?0:1+rng.Next()%96;
        for (U i=0;i<n;++i) {
            auto& m=models.emplace_back();
            if (trial%3==0 && i>=5) {
                m=models[rng.Next()%5];
                continue;
            }
            if (rng.Next()&1) m.root[0]=1;
            else {
                m.root[0]=m.root[1]=m.root[2]=.5f;
                m.root[3]=(rng.Next()&1)?.5f:-.5f;
            }
            for (int j=0;j<3;++j) m.root[4+j]=float(int(rng.Next()%15)-7);
            m.scale=(1+rng.Next()%6)*.25f;
            if (i==0) {
                m.root[4]=m.root[6]=0;
                m.root[5]=water+(trial%2?-2.4f:2.4f);
                m.scale=1;
            }
            m.animated=(rng.Next()&1)!=0;
            m.lod=rng.Next()%materials.size();
            m.set=int(rng.Next()%4)-1;
            m.first=palette[rng.Next()%4];
            m.second=palette[rng.Next()%4];
        }
        for (U i=0;i<(trial%37==1?55:trial%11);++i) {
            auto& l=lights.emplace_back();
            l.index=1+i;
            l.enabled=(rng.Next()%6)!=0;
            l.radius=(rng.Next()%21)*.5f;
            if (i==3) l.radius=1.e-7f;
            if (trial%37==1) l.radius=25;
            for (int j=0;j<3;++j) {
                float c=(!i && n)?models[0].root[j+4]:float(int(rng.Next()%14)-7);
                l.center[j]=c;
                l.dir[j]=rng.Value()/1000;
                l.bounds[j]=c-l.radius;
                l.bounds[j+3]=c+l.radius;
            }
        }
    }
};
inline void Group(U size,U lod,int order,U animated,U lights,int set,U a,U b,int water) {
    std::printf(" [%u/%u/%d/%u/%u/%d/%08x/%08x/%d]",size,lod,order,animated,lights,set,a,b,water);
}
inline void Member(U id,U a,U b) {
    std::printf(" %u.%u.%u",id,a,b);
}

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (trial=0;trial<n;++trial) {
        Sample s;
        std::printf("%u",trial);
        d.Test(s);
        std::puts("");
    }
    return 0;
}
} // namespace unitqueue
