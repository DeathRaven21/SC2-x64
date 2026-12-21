#pragma once
#include "float_fixture.h"

namespace motor {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
struct Pose { float q[4],x,y,z; };
struct Push { float x,y,z,strength; bool uproot; };
struct Data {
    Pose pose{};
    Push a,b;
    float size,speed;
    float vars[4];
    bool two;
    explicit Data(U i) {
        floats::Random rng{i+0x7837e0};
        auto step=[&](){ return float(int(rng.Next()%513)-256)/256; };
        switch (i%5) {
        case 0: pose.q[0]=1;break;
        case 1: pose.q[2]=1;break;
        case 2: pose.q[0]=pose.q[3]=0.70710677f;break;
        case 3: pose.q[0]=pose.q[2]=pose.q[3]=.5f;pose.q[1]=-.5f;break;
        default: pose.q[0]=.8f;pose.q[2]=.6f;break;
        }
        pose.x=4+step()*5;pose.y=step()*25;pose.z=3+step()*6;
        size=(1.25f+step())*7;
        a={step(),step(),step(),i%7?step()*2:0,bool(i%2)};
        b={step(),step(),step(),step(),bool(i%3)};
        speed=i%13?step()*12:0;
        two=(i%4)<2;
        vars[0]=.1f+step()*.15f;vars[1]=.5f+step()*.25f;
        vars[2]=.5f+step()*.5f;vars[3]=.1f+step()*.25f;
        if (!i) {
            a={0,0,0,0,false};
            b=a;
        }
    }
};
inline void Terrain(std::uint16_t* dst) {
    for (int z=0;z<9;++z) for (int x=0;x<9;++x) dst[z*9+x]=std::uint16_t(312*z+175*x+x*z);
}
inline void Print(float heading,float angle,float speed,bool uprooted,const Pose& p,float scale,bool dirty) {
    floats::Print(heading);floats::Print(angle);floats::Print(speed);
    std::printf("%d ",int(uprooted));
    floats::Print(p);floats::Print(scale);std::printf("%d\n",int(dirty));
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):2048;
    Driver d;
    for (U i=0;i<n;++i) d.Run(Data(i),i);
    return 0;
}
} // namespace motor
