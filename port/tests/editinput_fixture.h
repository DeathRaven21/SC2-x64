#pragma once
#include "float_fixture.h"
#include <string>
#include <utility>

namespace editinput {
using U=unsigned;
using floats::Bits;
inline U trial;
inline bool Bit(int i) { return (trial*0x5836aa29u>>i)&1; }
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"edit input mismatch at %u\n",trial);std::abort(); }
}
inline const char* Contents(int index) {
    const char* samples[]={"","alpha beta gamma","second\tline",u8"café été",u8"atlas 火 end", " alpha   "};
    return samples[(index+trial)%6];
}
inline int Limit() { return Bit(8)?32:9; }
inline const char* ReadText() {
    std::printf(" paste");
    return Bit(1)?u8"pâte 火":"text added";
}
inline void WriteText(const wchar_t* value) {
    std::printf(" copy[");
    while (*value) std::printf("%04x",unsigned(*value++));
    std::putchar(']');
}
inline bool Dispatched(U type,U key,const char* text) {
    std::printf(" %u/%u[%s]",type,key,text);
    return ((trial+type+key)&1)==0;
}
inline int Fit(const char* value,float x) {
    int index=0;
    while (*value && x>=4.5f) {
        if ((*value&0xc0)!=0x80) { ++index;x-=4.5f; }
        ++value;
    }
    return index;
}
inline void Box(int current,bool keyboard,bool focus,const char* text,int cursor,int start,int end,
                int anchor,int count) {
    std::printf(":%d,%d%d[%s]%d,%d,%d,%d,%d",current,keyboard,focus,text,cursor,start,end,anchor,count);
}
template<class Probe> int Run(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        Probe p;
        std::printf("%u",trial);
        p.Acquire(0,Bit(7));
        p.Show(0);
        auto send=[&](int index,U type,U key,U mask,float x=0) {
            bool result=p.Event(index,type,key,mask,x);
            Check(result==(((trial+type+key)&1)==0));
            p.Show(index);
        };
        send(0,5,1,Bit(4)?8:0,float(trial%41)-.25f);
        send(0,6,1,Bit(5)?8:0,float(trial%51)+.5f);
        send(0,7,1,8,7);
        const unsigned keys[]={8,9,13,27,127,314,315,316,317,318,324,396,397,300,
                               65,0x674e,3,22,24,299,0x03b1,31};
        unsigned key=keys[trial%std::size(keys)],modifiers=(trial/std::size(keys))%8;
        send(0,11,key,modifiers);
        p.Show(1);p.Show(2);
        p.Acquire(0,false);
        send(0,11,315,0);
        send(0,11,318,Bit(9)?3:1);
        send(0,11,key,modifiers);
        p.Acquire(1,Bit(0));
        send(1,11,316,3);
        send(1,11,3,2);
        send(1,11,324,Bit(3)?1:2);
        send(1,11,24,2);
        send(1,11,22,2);
        send(1,11,9,0);
        p.Show(0);p.Show(2);
        p.Release(2);p.Show(2);
        p.Acquire(0,true);
        send(0,11,27,0);
        send(0,11,27,0);
        std::putchar('\n');
    }
    return 0;
}
} // namespace editinput