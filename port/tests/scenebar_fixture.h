#pragma once
#include "sceneimage_fixture.h"

namespace scenebar {
using sceneimage::U;
using sceneimage::Bits;
using sceneimage::Load;
using sceneimage::Get;
using sceneimage::serial;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"status %d\n",line); std::abort(); }
}
struct Case : sceneimage::Case {
    int Direction() const { return int(i%8)-1; }
    U Interactive() const { return i%7<5?1:i%7==5?2:0; }
    U Adjust() const { return i%3; }
    bool OtherCapture() const { return i%4==2; }
    float Degrees() const { return i%13==4?sceneimage::FromBits(0x7f812345):float(i%29)*.25f; }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(136),rect=p.Space(28);
        Put(p.raw,120,1);p.Link(124,pos);
        p.Link(pos+16,rect);p.String(pos+20,"fixture");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);
        Put(p.raw,pos+108,Bits(Opacity()));p.String(pos+112,Name());
        Put(p.raw,pos+116,U(Direction()));Put(p.raw,pos+120,Adjust());
        Put(p.raw,pos+124,Bits(Degrees()));Put(p.raw,pos+128,Color());
        Put(p.raw,pos+132,Interactive());
        for (U j=0;j<7;++j) Put(p.raw,rect+4*j,Bounds()[j]);
        return p.Finish();
    }
};
inline Case config{};
inline void State(U sheet,U opacity,U color,U step,int axis,int adjust,U value,U queued,U controls) {
    std::printf(" [%u %08x.%08x %08x %d.%d %08x %u.%u]",sheet,opacity,color,step,axis,adjust,value,queued,controls);
}
inline bool Action(U type,U value,bool held,int capture) {
    std::printf(" e%u.%08x.%d.%d",type,value,held,capture);
    return (type+config.i)%5<=1;
}
template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&geometry::Digest;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();p.Refresh();p.Report();p.Finish();p.Report();
        auto event=[&](U type,U key,float x,float y) {
            bool result=p.Event(type,key,x,y);
            std::printf(" =%d",result);
        };
        event(1,1,17,32);
        event(5,2,39,120);
        event(1,2,-10,60);
        event(5,1,56,90);
        event(1,1,80.25f,110.75f);
        event(4,0,0,0);
        event(1,0,-100,240);
        event(1,0,360,-210);
        event(7,2,52,65);
        event(1,0,37,18);
        event(6,1,28,25);
        p.Report();
        p.Change();
        p.Report();
        event(5,1,float(int(i%119)-13),float(i%98));
        event(7,1,23,68);
        event(5,1,sceneimage::FromBits(0x7fc12345),20);
        event(1,1,42,sceneimage::FromBits(0x7fc12345));
        event(7,1,72,18);
        event(8,0,55,160);
        p.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scenebar