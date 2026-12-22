#pragma once
#include "client_fixture.h"
#include "float_fixture.h"

namespace driverinput {
using clients::Check;
using clients::U;
using floats::Bits;
inline U signals;
struct Sample {
    U trial;
    int focus;
    bool flag;
    U count;
    std::int64_t now,epoch;
    explicit Sample(U i) : trial(i),focus(int(i%5)-1),flag(i&1),count(i*3%5),
        now(0x200000000LL+i*17),epoch(now-(i%11 ? 0x100000000LL+i:0)) {}
};

template<class Camera> void Configure(Camera& c,U index,const Sample& s,U step) {
    U group=s.trial/5,tag=s.trial*11+index;
    float f=float(tag+1);
    float pose[]{1.f,0.f,0.f,0.f,f,-f,10.f};
    if (step==3 && index+1==s.count && group%5==0) pose[group%7]-=.5f;
    if (step>=1 && group%13==1) pose[3]=-0.f;
    if (group%29==7) pose[4]=floats::FromBits(0x7f812345);
    std::memcpy(&c.pose,pose,sizeof pose);
    auto& m=c.matrices;
    for (U r=0;r<4;++r) for (U j=0;j<4;++j) {
        m.projection.row[r][j]=float(tag+r*4+j);
        m.view.row[r][j]=float(int(tag)-int(4*r+j));
        m.viewProjection.row[r][j]=-float(step+r*4+j);
    }
    if (step==3 && index+1==s.count) {
        U row=group/4%4,col=group%4;
        switch (group%5) {
        case 1:m.projection.row[row][col]+=.25f;break;
        case 2:m.view.row[row][col]-=.25f;break;
        case 3:m.projection.row[row][col]=floats::FromBits(0x7f812356);break;
        case 4:m.view.row[row][col]=floats::FromBits(0xffc00123);break;
        }
    }
    // Only pose, view and projection are equality keys.
    c.lod=f+.25f*float(step);
    c.width={f,0,1,2};
    c.pixel={0,f,2,3};
    c.scaled={floats::FromBits(0xff801111),1,2,3};
    c.origin={f,-f};
    c.size={float(step),float(step+1)};
    for (auto* planes:{&c.local.planes,&c.world.planes}) {
        U n=(tag+step)%11;
        planes->resize(n,{});
        for (U i=0;i<n;++i) planes->mStart[i]={{f,float(step),float(i)},f+float(i)};
    }
}
template<class Camera> void Show(const Camera& c) {
    floats::Print(c.pose);
    floats::Print(c.matrices.projection);
    floats::Print(c.matrices.view);
    floats::Print(c.matrices.viewProjection.row[0][0]);
    floats::Print(c.lod);floats::Print(c.scaled);floats::Print(c.size);
    for (auto* planes:{&c.local.planes,&c.world.planes}) {
        U n=U(planes->mEnd-planes->mStart);
        std::printf("%u/",n);
        if (n) floats::Print(planes->mStart[n-1]);
    }
}

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<n;++i) {
        Sample s(i);
        d.Begin(s);
        for (U step=0;step<4;++step) d.Update(s,step);
        d.Capture();
        std::puts("");
    }
    return 0;
}
} // namespace driverinput
