#pragma once
#include "effectview_fixture.h"

namespace fxparticle {
using fxview::Vec;
using fxview::U;
using fxview::Emit;
using fxview::Bits;

inline bool Fog(U tick,Vec p,U requested) {
    return requested==8 && p.x+p.z>fxview::Value(tick);
}

struct Trial {
    U k;
    float params[26]{};
    Vec keys[27][3]{};
    U count[27]{};
    static constexpr int width=17;
    std::uint16_t heights[width*width]{};
    gpg::Matrix4 matrix{};
    explicit Trial(U i) : k(i) {
        for (U j=0;j<width*width;++j) heights[j]=std::uint16_t(80+(j%width)*8);
        params[0]=.125f;
        params[1]=-.5f;
        params[2]=.75f;
        params[3]=float(i%8)*.125f;
        params[4]=i%13==12 ? 5.f:-1.f;
        params[5]=i%19==13 ? .625f:float(3+i%5);
        params[6]=i%7==5 ? .375f:1.f;
        params[7]=float(i%5);
        params[8]=i%4==0 ? 1.f:4.f;
        params[9]=(i>>1)&1;
        params[10]=(i>>2)&1;
        params[11]=float(i%9)*.25f;
        params[12]=i%7==4;
        params[13]=i&1;
        params[14]=i%3==2 ? 3.f:1.f;
        params[15]=i%5==2;
        params[16]=i%10<4 ? -102.f:float(i%11);
        params[17]=i%3==1;
        params[18]=i%8==5 ? .53f:.25f*(i%5+1);
        params[19]=12;
        params[20]=(i>>3)&1;
        params[21]=i%6==0;
        params[22]=i%11==10;
        params[23]=i%5==3;
        params[24]=i%5==4;
        params[25]=i%7==6;
        for (U j=0;j<27;++j) {
            count[j]=(i%4==0 || (i*37+j*7)%9<4) ? 1:3;
            for (U n=0;n<count[j];++n) {
                float y=float(int((i+17*j+n*73)%113)-56)*.03125f;
                if (j==0) y=.375f*(1+(n+i)%9);
                if (j==1) y=i%12==0 ? 30.f:2.125f+float((i+n)%6);
                if (j==19) y=float(int(i%4)-1)+.75f;
                float spread=count[j]>1 ? .625f:0.f;
                if (i%9==7 && j==4) spread=.5f;
                keys[j][n]={.5f+2*n,y,spread};
            }
        }
        auto& m=matrix.row;
        m[0][2]=-1.f;m[1][1]=1.f;m[2][0]=1.f;
        m[3][0]=float(5+i%7);m[3][1]=2;m[3][2]=7.5f;m[3][3]=1;
    }
    U CameraCount(U frame) const { return (k%11<3 && frame<2) || frame==4 ? 0:1+k%2; }
    template<class C> void Camera(C& c,U frame,U index) const {
        c.world.planes.resize(0,{});
        c.world.planes.resize(1,gpg::Plane{{1,0,0},frame==6 && !index ? -30.f:20.f});
        c.world.Rebuild();
        c.scaled={0,0,0,frame==3 && !index ? 14.f:1.f};
    }
    U Seed() const { return k*31337+2654435761u; }
    int Army() const { return int(k%3)-1; }
    Vec WaterProbe(U tick) const { return {0,fxview::Value(k+tick),0}; }
    bool Water() const { return k%17!=8; }
    bool Distortion() const { return k%5==2; }
};

template<class Rig> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U k=0;k<count;++k) {
        Trial t(k);
        Rig rig(t);
        for (U j=0;j<12;++j) {
            Emit(k);Emit(j);
            bool dead=rig.Tick(t,j);
            std::puts("");
            if (dead) break;
        }
    }
    return 0;
}
} // namespace fxparticle
