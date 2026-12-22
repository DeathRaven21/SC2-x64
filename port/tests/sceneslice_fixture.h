#pragma once
#include "sceneimage_fixture.h"

namespace sceneslice {
using sceneimage::U;
using sceneimage::Bits;
using sceneimage::Check;
using Paths=std::array<std::string,9>;

struct Case:sceneimage::Case {
    bool Nine() const { return (i&1)!=0; }
    unsigned Count() const { return Nine()?9:3; }
    float Alpha() const {
        constexpr float values[]={0.f,1.f,.33333f,1.375f,-.75f,.5f,2.f,.99999f};
        return values[(i>>1)%8];
    }
    std::array<U,7> Box() const {
        auto a=Bounds();
        a[1]=a[0]+((i*13)%213);
        a[3]=a[2]+((i*33)%127);
        return a;
    }
    float Width(U id) const { return float((31*i+7*id)%51)+.25f; }
    float Height(U id) const { return float((17*i+23*id)%43)+.625f; }
    Paths Names(U stage) const {
        Paths names;
        for (U j=0;j<Count();++j) {
            if (stage==2 && i%7==0) continue;
            if (stage==0 && i%11<3 && j==i%Count()) continue;
            if (stage==2 && i%11<3 && j==(i+1)%Count()) { names[j]="missing"; continue; }
            if (stage==1 && i%5==1) { names[j]="repeated"; continue; }
            auto prefix=(stage+j)%3?"s":"ui/a much longer path/";
            names[j]=prefix+std::to_string(stage)+"_"+std::to_string(j);
        }
        return names;
    }
    Bytes Build() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(Nine()?152:128),rect=p.Space(28),table=8+8*(Nine()?13:12);
        Put(p.raw,table,1);p.Link(table+4,pos);
        p.Link(pos+16,rect);p.String(pos+20,"frame");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);Put(p.raw,pos+108,Bits(Alpha()));
        auto names=Names(0);
        for (U j=0;j<Count();++j) p.String(pos+112+4*j,names[j]);
        Put(p.raw,pos+112+4*Count(),Color());
        for (U j=0;j<7;++j) Put(p.raw,rect+j*4,Box()[j]);
        return p.Finish();
    }
};

inline Case config{};
inline U serial;
inline bool Load(const char* path) {
    std::printf(" L%s",path);
    if (!*path || !std::strcmp(path,"missing")) return false;
    Check(++serial<96);
    return true;
}
inline void Get(U id) { std::printf(" G%u",id); }
inline void Measure(U id) { std::printf(" M%u",id); }
inline void Draw(U id) { std::printf(" D%u",id); }
inline void State(U alpha,U color,U queued,U controls) {
    std::printf(" [%08x %08x %u/%u]",alpha,color,queued,controls);
}
inline void Value(const char* name,U id) { std::printf(" %s=%u",name,id); }

template<class Probe> int Run(int argc,char** argv) {
    (void)&uiscene::Generate;
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe probe;
        probe.Report();
        if (config.Queued()) probe.Finish();
        probe.Refresh();
        probe.Report();
        probe.Set(config.Names(1));
        probe.Report();
        if (i%4==1 || i%4==2) probe.Render();
        probe.Collect(true);
        probe.Set(config.Names(2));
        probe.Report();
        if (i%7==0 || i%9==2) probe.Render();
        probe.Finish();
        probe.Report();
        if (i%11<3 || i%7==0) probe.Render();
        probe.Set(config.Names(3));
        probe.Update();
        probe.Render();
        std::puts("");
    }
    return 0;
}
} // namespace sceneslice
