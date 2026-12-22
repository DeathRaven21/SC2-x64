#pragma once
#include "labelinit_fixture.h"

namespace editinit {
using labelinit::U;
using labelinit::Bits;
using labelinit::State;
using labelinit::Check;
using labelinit::Acquire;
using labelinit::Measure;
using labelinit::setup;
struct Case {
    U i;
    const char* Key() const { return i&1?"body":"title"; }
    const char* Input() const { return i%5==2?"":(i&2?u8"入力 β":"User-provided text"); }
    U Limit() const { return i%1025; }
    U Color() const { return 0x9ff7730+i*15779917u; }
    U Background() const { return ~Color(); }
    U Selected() const { return Color()^0x00ffffff; }
    U Caret() const { return i*960007u; }
    U Shadow() const { return i%3; }
    float Period() const { return .7f+.05f*(i%17); }
    float Low() const { return -.1f*(i%5); }
    float High() const { return .4f*(i%7); }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(156),rect=p.Space(28);
        Put(p.raw,88,1);p.Link(92,pos);
        p.Link(pos+16,rect);p.String(pos+20,"edit");p.String(pos+24,"");
        Put(p.raw,rect+4,400);Put(p.raw,rect+12,30);
        Put(p.raw,pos+28,7);Put(p.raw,pos+32,1);
        p.String(pos+112,Key());p.String(pos+132,Input());
        Put(p.raw,pos+116,Color());Put(p.raw,pos+120,Selected());Put(p.raw,pos+124,Background());
        Put(p.raw,pos+128,Shadow());Put(p.raw,pos+136,Caret());Put(p.raw,pos+140,Bits(Period()));
        Put(p.raw,pos+144,Bits(Low()));Put(p.raw,pos+148,Bits(High()));Put(p.raw,pos+152,Limit());
        return p.Finish();
    }
};
inline void Box(const char* value,U cursor,U first,U count,U limit,float opacity) {
    std::printf(" {%s}:%u,%u,%u,%u,%08x",value,cursor,first,count,limit,Bits(opacity));
}
template<class Probe> int Run(int argc,char** argv) {
    (void)&uiscene::Generate;
    auto n=argc>1?U(std::atoi(argv[1])):256;
    Probe host;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        host.Open(Case{i});
        host.Report();
        for (const char* key:{"alias","title","No such key","body","broken","title"}) {
            host.Bind(key);
            host.Report();
        }
        host.Close();
        std::puts("");
    }
    return 0;
}
} // namespace editinit