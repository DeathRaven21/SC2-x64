#include "orig32.h"
namespace rotationmath {
struct Q { float w,x,y,z; };
struct E { float roll,pitch,yaw; };
}
#include "../rotationmath_fixture.h"

namespace rotationmath {
void Test(const Input& t) {
    Q q=t.a,r;
    Print(*reinterpret_cast<const float*>(Call(0x51f110,{0,P(&q)},{t.component})));
    Call(0x51f120,{0,P(&q)},{P(&r)});
    Print(r);
    Print(CallF(0x51f170,{0,P(&q)},{P(&t.b)}));
    Print(CallF(0x51f610,{P(&q)}));
    Print(Call(0x51f2c0,{0,0,0,0,P(&q),P(&t.b)})&255);
    Call(0x51f1a0,{0,P(&q)});
    Print(q);
    Call(0x51cd20,{P(&r),P(&t.axes)});
    Print(r);
    Call(0x51f7d0,{P(&r)},{Bits(t.angles.roll)});
    Print(r);
    Call(0x51f800,{P(&r)},{Bits(t.angles.pitch)});
    Print(r);
    Call(0x51f830,{P(&r)},{Bits(t.angles.yaw)});
    Print(r);
    Call(0x51f860,{P(&r),0,P(&t.b)},{P(&t.a)});
    Print(r);
    Call(0x51cea0,{P(&r),P(&t.angles)});
    Print(r);
    M m;
    Call(0x51df70,{0,P(&t.angles),P(&m)});
    Print(m);
    E angles;
    Call(0x51daa0,{0,0,0,0,P(&m),P(&angles)});
    Print(angles);
    Call(0x51daa0,{0,0,0,0,P(&t.axes),P(&angles)});
    Print(angles);
    Print(*reinterpret_cast<const M*>(Call(0x51e400)));
    Print(Call(0x51e0f0,{P(&m)}));
    Print(Call(0x51e0f0,{P(&t.axes)}));
    auto a=t.axes;
    Call(0x51dfc0,{0,0,0,0,P(&a)});
    Print(a);
    Print(Call(0x51e0f0,{P(&a)}));
    Call(0x51e470,{0,P(&t.axes.row[2]),P(&t.axes.row[1])},{P(&a)});
    Print(a);
    Print(Call(0x51e0f0,{P(&a)}));
    q=t.a;
    Print(Call(0x51d050,{0,0,0,0,P(&q)},{Bits(t.step)})&255);
    Print(q);
    uint32_t done=0;
    Call(0x51d140,{0,0,0,0,0,P(&r)},{P(&t.a),P(&t.b),Bits(t.step),P(&done)});
    Print(r);
    Print(done);
    Print(float(CallF(0x51f780,{},{Bits(t.a.x),Bits(t.a.w)})));
    Call(0x51d4c0,{P(&t.b),P(&t.a)},{P(&r),Bits(t.t)});
    Print(r);
}
} // namespace rotationmath
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rotationmath::Run(argc,argv);
}
