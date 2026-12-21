#include "orig32.h"
#include "../aimmath_fixture.h"

namespace aimmath {
struct Vec { float x,y,z; };
struct Mat { Vec row[3]; };
struct Pose { struct { float w,x,y,z; } rotation; Vec position; };

void Test(U i,const Pose& pose,const Vec& target,const Vec& velocity,const Mat& m,
          float speed,float gravity,float pitch) {
    Vec out{};
    U source=P(&pose.position),dest=P(&target),v=P(&velocity);
    U manip[0xB4/4]{};
    unsigned char physics[0x90]{};
    for (int k=0;k<3;++k) {
        manip[0xb0/4]=k ? P(physics):0;
        physics[0x89]=k==2;
        Call(0x708610,{P(manip),dest},{P(&out),P(&pose),Bits(speed),v});
        Print(out);
    }
    float params[5]={0,gravity,0,.988f,0},a=-9,b=9;
    Print(Call(0x693520,{0,0,0,0,dest,source},
               {P(params),Bits(speed),i%7 ? P(&a):0,i%5 ? P(&b):0})&255);
    Print(a); Print(b);
    for (float angle:{a,b,pitch}) {
        Call(0x693640,{dest,source},{P(&out),Bits(angle)});
        Print(out);
    }
    float roll=0,yaw=0;
    Print(Call(0x70a580,{P(&yaw),0,0,0,P(&m),P(&roll)},{P(&pitch)})&255);
    Print(roll); Print(pitch); Print(yaw);
    Call(0x70b6a0,{P(&pose),0,0,0,v,P(&out)});
    Print(out);
    Print(CallF(0x70b6f0,{v}));
    Print(CallF(0x70b710,{P(&pose)}));
}
} // namespace aimmath

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x1098040);
    Call(0x1098090);
    using namespace aimmath;
    return Run<Pose,Vec,Mat>(argc,argv,Test);
}
