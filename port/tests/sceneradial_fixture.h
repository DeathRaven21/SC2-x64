#pragma once
#include "uiscene_fixture.h"
#include "float_fixture.h"
#include <array>

namespace sceneradial {
using uiscene::U;
using uiscene::Memory;
using floats::Bits;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"sceneradial %d\n",line);std::abort(); }
}
constexpr U maxItems=8,arrow=9,highlight=10,hand=11,root=12;

struct Data {
    U n;
    U Count() const { return n%17==3?0:n%5==1?3:8; }
    int Child(U index) const { return n%29==4?-1:n%11==5?3:int((index+n/7)%8); }
    bool Button(U index) const { return (n+index)%3!=0; }
    bool Enabled(U index) const { return (n/5+index)%3!=0; }
    int Mode() const { return n%13<9?3:int(n%3); }
    bool Retain() const { return n%7<=2; }
    U Indicator(U id) const { return (n+id)%11==2?0:(n+id)%13==3?122:id; }
    int Initial() const { return n%9==8?-1:int(n%9); }
    int Sectors() const { constexpr int k[]{8,8,8,8,12,7,5,4,11,16};return k[n%10]; }
    bool AllowX() const { return n%4<2; }
    Bytes Make() const {
        uiscene::Packed file;
        auto& bytes=file.raw;
        file.Space(152);
        Put(bytes,0,1280);
        Put(bytes,4,720);
        U groups=file.Space(108*hand),wheel=file.Space(124);
        Put(bytes,16,hand);file.Link(20,groups);
        Put(bytes,24,1);file.Link(28,wheel);
        for (U j=1;j<=root;++j) {
            auto pos=j==root?wheel:groups+(j-1)*108;
            auto rect=file.Space(28);
            file.Link(pos+16,rect);
            Put(bytes,rect+4,1280);Put(bytes,rect+12,720);
            Put(bytes,rect+24,Bits(.125f*j));
            file.String(pos+20,j==root?"rs_menu_wheel":"slice");
            file.String(pos+24,"");
            Put(bytes,pos+28,j);Put(bytes,pos+32,1);
            Put(bytes,pos+92,U(Child(j)));
            Put(bytes,pos+104,j);
        }
        // The visible pointer has a child. Recursive show/hide must reach it.
        U child=file.Space(4);
        Put(bytes,child,hand);
        auto pointer=groups+(arrow-1)*108;
        Put(bytes,pointer,1);file.Link(pointer+4,child);
        if (auto count=Count()) {
            auto list=file.Space(count*4);
            Put(bytes,wheel,count);file.Link(wheel+4,list);
            for (U j=0;j<count;++j) Put(bytes,list+4*j,j+1);
        }
        Put(bytes,wheel+108,Mode());Put(bytes,wheel+112,Retain()?7:0);
        Put(bytes,wheel+116,Indicator(arrow));Put(bytes,wheel+120,Indicator(highlight));
        return file.Finish();
    }
};

inline bool Receive(U id,U type,U button,U key,U mods,U x,U y,int rawX,int rawY) {
    // Synthesized focus changes leave raw sample bytes uninitialized on x86.
    if (type==21 || type==23) { rawX=rawY=0;Check(x==Bits(-1.f) && y==Bits(-1.f)); }
    else Check(type==5 || type==22);
    std::printf(" e%u.%u.%u.%u.%u.%x.%x.%d.%d",id,type,button,key,mods,x,y,rawX,rawY);
    return true;
}
inline void Report(int selected,U current,int x,int y,int rx,int ry,bool a,bool b,bool c,U pa,U pb) {
    std::printf(" [%d.%u %d.%d %d.%d %d%d%d %08x.%08x]",selected,current,x,y,rx,ry,a,b,c,pa,pb);
}
struct Stick { int x,y,sx,sy; };
inline Stick Sample(U i) {
    constexpr Stick bounds[]={
        {0,0,0,0},{7848,-7848,32767,32767},{7849,0,32767,0},{-7849,0,-32768,0},
        {0,7849,0,32767},{0,-7849,0,-32768},{-32768,32767,0,0},
        {32767,32767,24000,24000},{32767,32767,-24000,-24000},
        {32767,-32768,-24000,24000},{-32768,32767,24000,-24000}};
    if (i%20<std::size(bounds)) return bounds[i%20];
    auto next=[&] { i=i*1664525u+1013904223u;return int(i>>16)-32768; };
    return {next(),next(),next(),next()};
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        Data d{n};
        Memory io;io.data=d.Make();
        Probe p(io,d);
        std::printf("%u",n);
        auto send=[&](int type,int button=14,int axis=0,Stick s={}) {
            bool handled=p.Input(type,button,axis,s);
            std::printf(" >%d",handled);
        };
        p.ReportState();
        p.Highlight();
        send(13,2);send(16,2);
        send(13,4);send(16,4);send(16,3);send(15,2);
        send(12,14,2,Sample(n+2));
        send(12,14,1,Sample(n));
        p.ReportState();
        std::printf(" repeat%d",p.Reapply());
        p.Highlight();
        p.ReportState();
        send(13,2);send(16,2);
        std::printf(" direct%d",p.Set(Sample(n*7+31)));
        p.ReportState();
        send(12,14,1);
        p.ReportState();
        std::puts("");
    }
    return 0;
}
} // namespace sceneradial
