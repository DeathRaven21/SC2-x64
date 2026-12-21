#include "orig32.h"
#include "../drawmath_fixture.h"
namespace drawmath {
using floats::Bits;
using floats::Print;
void Test(Case t) {
    unsigned x=Bits(t.angle),a=P(&t.a),b=P(&t.b),c=P(&t.c),i=t.i,j=t.j;
    Print(CallF(0x459230,{},{x}));
    Print(CallF(0x45de40,{},{x}));
    Print(CallF(0x459950,{},{x}));
    Print(CallF(0x459960,{},{x}));
    Print(CallF(0x4599c0,{},{x}));
    Print(CallF(0x459250,{0,a}));
    Print(CallF(0x45dde0,{0,a}));
    Print(CallF(0x459260,{0,a}));
    Print(CallF(0x4594d0,{0,a},{i}));
    auto ref=Call(0x4594b0,{0,a},{i});
    Print(unsigned(ref==P(&t.a[t.j])));
    Print(unsigned(Call(0x4597e0,{0,a})==ref));
    Vector3 v{};
    Call(0x459270,{0,a},{P(&v),b});
    Print(v);
    float point[2]{};
    Call(0x459990,{0,a},{P(point),b});
    if (Call(0x459980,{0,P(point)})!=P(point) || Call(0x459970,{0,P(point)})!=P(point+1)) std::abort();
    Print(point);
    Call(0x4595f0,{0,a},{P(&v),b});
    Print(v);
    Print(CallF(0x4596c0,{0,a},{b}));
    Print(CallF(0x4599d0,{0,a}));
    Call(0x459710,{0,0,0,0,P(&v),c});
    Print(v);
    v=t.a;
    Print(CallF(0x459a10,{0,P(&v)}));
    Print(v);
    Matrix3 m{};
    Call(0x459310,{0,P(&m)},{unsigned(t.zero)});
    Print(m);
    *reinterpret_cast<float*>(Call(0x459380,{0,P(&m)},{i,j}))=t.c.y;
    Print(m);
    float q[4]{};
    if (Call(0x4595e0,{0,P(q)})!=P(q)) std::abort();
    Call(0x459800,{0,P(q)},{P(t.q)});
    Print(q);
    Call(0x4593a0,{0,P(q)},{P(&m)});
    Print(m);
    Call(0x459540,{0,P(q),0,0,c},{P(&v)});
    Print(v);
    Call(0x459820,{0,0,0,0,0,c},{P(q),Bits(t.a.x),Bits(t.a.y),Bits(t.a.z),
                                  Bits(t.b.x),Bits(t.b.y),Bits(t.b.z)});
    Print(q);
    Call(0x459540,{0,P(q),0,0,c},{P(&v)});
    Print(v);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return drawmath::Run(argc,argv);
}
