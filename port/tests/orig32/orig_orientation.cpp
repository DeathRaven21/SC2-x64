#include "orig32.h"
#include "../orientation_fixture.h"

namespace orientation {
struct Q { float w,x,y,z; };
void Test(const Input<Q>& t) {
    U a=P(&t.from),b=P(&t.to);
    Q q{};
    Call(0x541e50,{P(&q)},{Bits(t.yaw),Bits(t.pitch)});
    Print(q);
    Call(0x541fd0,{a,0,0,0,P(&q)});
    Print(q);
    V v{};
    Call(0x542160,{P(&v)},{Bits(t.yaw),Bits(t.pitch)});
    Print(v);
    M m{{t.from,t.to,v}};
    Call(0x542190,{P(&m),a});
    Print(m);
    Call(0x5421c0,{P(&m),a});
    Print(m);
    Print(CallF(0x542240,{a}));
    Print(CallF(0x5422c0,{P(&t.q)}));
    Print(CallF(0x5436e0,{},{Bits(t.asin)}));
    Call(0x543720,{b,0,0,0,a,P(&q)});
    Print(q);
    q=t.q;
    Call(0x542350,{},{P(&q),Bits(t.to.x),Bits(t.to.y),Bits(t.to.z)});
    Print(q);
}
} // namespace orientation
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    return orientation::Run<orientation::Q>(argc,argv,orientation::Test);
}
