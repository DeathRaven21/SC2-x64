#include "orig32.h"
#include "../primitive_fixture.h"

namespace primitives {
using U=uint32_t;
struct Box { Vector3 center,axis[3],extent; };
void Test(const Sample<Box>& s,U index) {
    U query[8]{},q=P(query);
    const U box=P(&s.box),sphere=P(&s.sphere);
    Check(Call(0xd95fe0,{0,q},{box,sphere})==q && query[0]==0x130b274);
    Check(Call(0xd96060,{0,q})==box && Call(0xd96080,{0,q})==sphere);
    Check(Call(0xd96a50,{0,q})==q+20);
    const auto v=s.velocity0-s.velocity1;
    const auto e=s.box.extent,c=s.sphere.center,d=c-e;
    const auto r=s.sphere.radius;
    const auto v0=P(&s.velocity0),v1=P(&s.velocity1);
    Print(Call(0xd960a0,{0,q})&255);
    Check(!(Call(0xd994d0,{0,q},{Bits(s.time),v1,v0})&255));
    Check(!(Call(0xd99500,{0,q})&255));
    Print(Call(0xd963b0,{0,q},{Bits(s.time),v1,v0})&255);
    Print(Call(0xd99530,{0,q}));
    Print(CallF(0xd99510,{0,q}));
    // Only the branch for an initially contained center writes the
    // contact point from defined coordinates.
    if (query[2]==8) for (int i=5;i<8;++i) Print(query[i]);
    Print(CallF(0x543f00,{},{Bits(r*r)}));
    Print(CallF(0xd96a70,{},{Bits(d.x),Bits(d.y),Bits(d.z),Bits(v.x),Bits(v.y),Bits(v.z),Bits(r*r)}));
    Print(CallF(0xd96b10,{},{Bits(d.x),Bits(d.z),Bits(v.x),Bits(v.z),Bits(v.x*v.x+v.z*v.z),Bits(r*r)}));

    Vector3 out{13,17,19};
    auto result=[&](U code) { Print(code); Print(query[1]); Print(out); };
    const U x=P(&out.x),y=P(&out.y),z=P(&out.z);
    for (U addr:{0xd96b90,0xd97190}) {
        result(Call(addr,{0,q},{Bits(e.x),Bits(e.y),Bits(e.z),Bits(c.x),Bits(c.y),Bits(c.z),
                               Bits(v.x),Bits(v.y),Bits(v.z),x,y,z,index&1}));
    }
    result(Call(0xd96f50,{0,q},{Bits(c.y),Bits(e.x),Bits(e.y),Bits(e.z),Bits(d.x),Bits(d.z),
                               Bits(v.x),Bits(v.y),Bits(v.z),x,y,z}));
    result(Call(0xd97420,{0,q},{Bits(e.x),Bits(e.y),Bits(e.z),Bits(c.x),Bits(c.y),Bits(c.z),
                               Bits(v.x),Bits(v.y),Bits(v.z),x,y,z}));
    Check(Call(0xd990c0,{0,q},{0})==q && query[0]==0x130b2cc);
    Check(Call(0xd99550,{0,q})==q);
    Check(!(Call(0xd994e0,{0,q})&255));
    Check(!(Call(0xd994f0,{0,q},{Bits(s.time),v0,v1})&255));
    Check(Call(0xd99750,{0,q},{0})==q);
}
} // namespace primitives

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return primitives::Run<primitives::Box>(argc,argv,primitives::Test);
}
