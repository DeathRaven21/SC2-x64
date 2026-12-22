#include "orig32.h"
#include "../boxcircle_fixture.h"

namespace primitives {
using U=uint32_t;
struct Pt { float x,y; };
struct Box { Pt center,axis[2]; float extent[2]; };
struct Circle { Pt center;float radius; };
void Test(const Box& b,const Circle& c,Pt v,Pt w,float time,U index) {
    Box box;
    Check(Call(0xb30d40,{0,P(&box)},{P(&b.center),P(b.axis),P(b.axis+1),Bits(b.extent[0]),Bits(b.extent[1])})==P(&box));
    Print(box);
    Pt ray[]{c.center,index%11==0?Pt{}:v},normal{};
    Check(Call(0xb466a0,{0,P(&w)},{P(&normal)})==P(&normal));
    Print(normal);
    U hit[10]{},p=P(hit);
    Check(Call(0xdacbb0,{0,p},{P(ray),P(&box)})==p && hit[0]==0x130b5b4);
    Check(Call(0xdacc30,{0,p})==P(ray) && Call(0xdacc50,{0,p})==P(&box));
    Print(Call(0xdacc70,{0,p})&255);
    Print(Call(0xdace50,{0,p})&255);
    Print(Call(0xdaceb0,{0,p}));
    Print(hit[2]);
    for (U i=0;i<hit[5];++i) {
        Check(Call(0xdaced0,{0,p},{i})==p+24+8*i);
        Print(hit[6+i*2]); Print(hit[7+i*2]);
    }
    Check(Call(0xdad280,{0,p},{0})==p && hit[0]==0x130b2b4);
    float start=-c.radius,end=std::fabs(time);
    U count=0,type=0;
    Pt points[2]{};
    Print(Call(0xdd7080,{},{Bits(start),Bits(end),P(ray),P(ray+1),P(&box),index%2,
                           P(&count),P(points),P(&type)})&255);
    Print(count); Print(type); Print(points);
    Print(Call(0xdd6fb0,{},{Bits(v.x),Bits(w.y),P(&start),P(&end)})&255);
    Print(start); Print(end);
}
} // namespace primitives
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace primitives;
    return Planar<Box,Circle,Pt>(argc,argv,Test);
}
