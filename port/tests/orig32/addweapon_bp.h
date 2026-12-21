#pragma once
#include "weapon_script.h"
#include "../float_fixture.h"

namespace addweapon {
using U=std::uint32_t;
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Blueprint {
    U bp[0x3c0/4]{},b=P(bp);
    U head[6]{},node[6]{P(head),P(head),P(head),1,1};
    explicit Blueprint() {
        Byte(P(head)+0x15)=1;head[1]=P(node);Word(b+0x1d4)=P(head);
        Byte(b+0x122)=1;
        Word(b+0x84)=6;Word(b+0xc8)=Bits(180);Word(b+0xdc)=Bits(8);Word(b+0xd8)=Bits(50);
        for (U off:{0x60,0x2b0,0x2e8,0x304,0x320,0x33c,0x358}) Word(b+off+24)=15;
        Call(0x5aa410,{0,0,0,0,b+0x288});
    }
    template<class Sample> void Prepare(U i,const Sample& s) {
        Byte(b+0x12d)=(s.wait>>i)&1;Byte(b+0x130)=(s.manual>>i)&1;Byte(b+0x12e)=i==s.count;
        Word(b+0x100)=Bits(s.rate);Word(b+0x118)=Bits(s.seconds);
        char label[]{char('a'+i),0};Call(0x405770,{0,b+0x2e8},{P(label),1});
    }
    ~Blueprint() {
        Call(0x5a7c20,{b+0x288});
        for (U off:{0x60,0x2b0,0x2e8,0x304,0x320,0x33c,0x358}) Call(0x4034a0,{0,b+off});
    }
};
} // namespace addweapon
