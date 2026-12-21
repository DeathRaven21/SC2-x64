#include "fresh_script.h"
#include "../bulkunit_fixture.h"

namespace bulkunit {
static void Play(U sim,const Trial& t) {
    U rules=Word(sim+0x8cc),armies=Word(sim+0x938);
    Verify(Word(sim+0x93c)-armies==8);
    U units[8]{};
    for (U j=0;j<t.num;++j) {
        spawn32::Creation spec{};
        spec.army=Word(armies+4*((j+1)%2));
        spec.bp=Call(0x5b6f60,{0,rules},{1});
        spec.pose[0]=1;spec.pose[4]=t.x+j*4;spec.pose[5]=t.spawnHeight;spec.pose[6]=t.z;
        spec.flag24=spec.flag25=spec.flag30=1;spec.mode=t.layer;
        units[j]=Call(0x87bd40,{0,0,0,0,P(&spec)},{1});
        Verify(units[j]);
    }
    *reinterpret_cast<unsigned char*>(sim+0x906)=t.enabled;
    Word(sim+0x954)=255;
    Call(0x107a150);Call(0x107a1c0);
    for (int k=0;k<2;++k) {
        Call(0x861fa0,{},{sim,P(t.command.c_str()),0,0,0});
        for (U j=0;j<t.num;++j) {
            U unit=units[j];
            Show(Word(unit+0x18d)&255);
            Show(Word(unit+0x1a9)&255);
        }
    }
    Call(0x10ae4a0);Call(0x10ae430);
}
} // namespace bulkunit

int main(int argc,char** argv) {
    return freshscript::Cases<bulkunit::Trial>(argc,argv,{},bulkunit::Play);
}
