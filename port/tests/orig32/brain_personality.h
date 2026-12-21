#pragma once
#include "brain_lists.h"
#include "../brainperson_fixture.h"

namespace brainperson32 {
using namespace bvser32;
using brainperson::Require;
using brainperson::Sample;
using platoon32archive::Raw;
inline U pair,profile,strings;

inline void Register() {
    brainlists32::Register();
    if (!Word(0x1937c00)) Call(0x1068a30);
    squad32::CheckHelper(0x18d71e4,0x672850,0x672880,0x6728b0,0x675b20,0x6728e0,0x672910);
    squad32::CheckHelper(0x18d725c,0x672b10,0x675df0,0x672a80,0x675b80,0x672ab0,0x672ae0);
    squad32::CheckHelper(0x18d72d4,0x672ba0,0x672bb0,0x672bc0,0x675be0,0x672bf0,0x672c20);
    for (U f:{0x106eb60,0x106eb80,0x106ebc0,0x106ebe0,0x106ec20,0xb661b0}) Call(f);
    profile=Lookup(0x153fb6c);
    pair=Lookup(0x15438f0);
    U t=Lookup(0x1535450);
    strings=Call(Slot(t,6),{0,t});
    Require(pair && profile && strings);
}
inline void Finish() {
    for (U f:{0x10a6720,0x10a66f0,0x10a6690,0x10a6660,0x10a6600}) Call(f);
    brainlists32::Finish();
}
inline U Create(U helper=0x672b10) {
    U out[6]{};
    Call(helper,{0,0,0,0,P(out)},{0,0,0,P(out)});
    Require(out[0] && out[1]==profile && out[4]==1);
    return out[0];
}
inline void Delete(U p) { Call(0x675df0,{},{p}); }
inline void Fill(U p,U sim,const Sample& d) {
    Word(p+0x34)=d.Sim()?sim:0;
    squad32::Text(p+0x38,d.Text(0,0));
    squad32::Text(p+0x54,d.Text(0,1));
    U k=0;
    for (U i=0x70;i<0x178;i+=4) if (i<0xe8 || (i>=0xf8 && i<0x138) || i>=0x148)
        Word(p+i)=Raw(d.Value(k++));
    Word(p+0x178)=Raw(d.Value(k));
    for (U n:{1,2}) {
        U v=p+(n==1 ? 0xe8:0x138);
        Call(Slot(strings,2),{0,strings},{v,d.Size(n)});
        for (U j=0;j<d.Size(n);++j) squad32::Text(Word(v+4)+28*j,d.Text(n,j));
    }
}
inline void Verify(U p,U sim,const Sample& d) {
    Require(Word(p+0x34)==(d.Sim()?sim:0));
    Require(squad32::Text(p+0x38)==d.Text(0,0) && squad32::Text(p+0x54)==d.Text(0,1));
    U k=0;
    for (U i=0x70;i<0x178;i+=4) if (i<0xe8 || (i>=0xf8 && i<0x138) || i>=0x148)
        Require(Word(p+i)==Raw(d.Value(k++)));
    Require(Word(p+0x178)==Raw(d.Value(k)));
    for (U n:{1,2}) {
        U v=p+(n==1 ? 0xe8:0x138);
        Require(Call(Slot(strings,1),{0,strings},{v})==d.Size(n));
        for (U j=0;j<d.Size(n);++j) Require(squad32::Text(Word(v+4)+28*j)==d.Text(n,j));
    }
}
} // namespace brainperson32