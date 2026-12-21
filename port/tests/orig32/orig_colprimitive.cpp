#include "orig32.h"
#include "../primitive_fixture.h"

namespace primitives {
using U=uint32_t;
struct Box { Vector3 center,axis[3],extent; };
struct Pose { float rotation[4]; Vector3 position; };
void Test(Sample<Box> s,unsigned index) {
    // Almost tangent rays exercise the negative discriminant tolerance.
    if (index%64>=20 && index%64<=25) {
        s.sphere={{},1.f};
        s.start={-1.f,floats::FromBits(0x3f800000u+index%64-20),0};
        s.end={2,s.start.y,0};
    }
    Sphere copy{};
    Check(Call(0x5316f0,{0,P(&copy)},{P(&s.sphere)})==P(&copy));
    Print(copy);
    gpg::AxisAlignedBox bounds{};
    Check(Call(0x531d60,{P(&bounds),P(&copy)})==P(&bounds));
    Print(bounds);
    U sphere[8]{},box[19]{};
    Check(Call(0x531110,{0,P(&s.sphere),P(&s.velocity0)},{P(sphere)})==P(sphere));
    Check(Call(0x531320,{P(&s.box),0,0,0,P(box),P(&s.velocity0)})==P(box));
    Check(*sphere==0x134c560 && *box==0x134c5ec);
    U entity[0x2c8/4]{};
    struct Contact { U type,owner; float depth; };
    Contact miss{155,0,19};
    Check(!(Call(0x761750,{0,0,0,0,P(sphere)},{P(entity),P(&miss)})&255));
    Check(!miss.owner && miss.depth==19);
    for (U* object:{sphere+0,box+0}) {
        auto* methods=reinterpret_cast<U*>(*object);
        U self=P(object);
        auto call=[&](unsigned i,std::initializer_list<U> args={}) { return Call(methods[i],{0,self},args); };
        for (int phase=0;phase<2;++phase) {
            if (phase) {
                Pose pose{{s.time,s.velocity0.x,s.velocity0.y,s.velocity0.z},s.start};
                call(5,{P(&s.velocity1)});
                call(3,{P(&pose)});
            }
            entity[0x1d4/4]=self;
            for (U target:{P(sphere),P(box)}) {
                Contact result{155,0,19};
                U found=Call(0x761750,{0,0,0,0,target},{P(entity),P(&result)})&255;
                Check(result.type==155 && result.owner==(found ? P(entity):0));
                Print(found);
                Print(result.depth);
            }
            Check(call(0,{P(&bounds)})==P(&bounds));
            Print(bounds);
            const U a=call(1),b=call(2);
            Check(a==(object==sphere ? self+4:0) && b==(object==box ? self+4:0));
            if (a) Print(*reinterpret_cast<Sphere*>(a));
            if (b) Print(*reinterpret_cast<Box*>(b));
            Vector3 offset{};
            Check(call(4,{P(&offset)})==P(&offset));
            Print(offset);
            for (auto* end:{&s.end,&s.sphere.center}) {
                struct { U guard; Vector3 position; float distance; } hit{155,{4,5,6},7};
                Print(call(6,{P(&s.start),P(end),P(&hit)})&255);
                Check(hit.guard==155);
                Print(hit.position);
                Print(hit.distance);
                hit={0,{4,5,6},7};
                U found=Call(0x761720,{0,0,P(end),0,P(&hit),P(entity)},{P(&s.start)})&255;
                Check(hit.guard==(found ? P(entity):0));
                Print(found);
                Print(hit.position);
                Print(hit.distance);
            }
            for (U target:{P(&s.box),P(&s.other),P(&s.sphere)}) {
                struct { U a,b; float depth; } result{155,257,19};
                Print(call(target==P(&s.sphere) ? 8:7,{target,P(&result)})&255);
                Check(result.a==155 && result.b==257);
                Print(result.depth);
            }
            for (auto* point:{&s.start,&s.end,&s.sphere.center})
                Print(call(9,{P(point)})&255);
        }
    }
}
} // namespace primitives

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x10677f0);
    return primitives::Run<primitives::Box>(argc,argv,primitives::Test);
}
