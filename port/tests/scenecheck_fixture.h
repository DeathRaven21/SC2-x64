#pragma once
#include "sceneimage_fixture.h"

namespace scenecheck {
using sceneimage::U;
using sceneimage::Bits;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"checkbox %d\n",line); std::abort(); }
}
using sceneimage::Load;
using sceneimage::Get;
using sceneimage::Draw;
using sceneimage::State;
using sceneimage::serial;

struct Case : sceneimage::Case {
    U Checked() const { return i%3; }
    bool Disabled() const { return i&2; }
    const char* Name(U index) const {
        constexpr const char* names[]{"up","over-long-path.dds","down","checked",
                                      "checked over","checked down","checked disabled","disabled"};
        if ((i+index)%19==0) return "";
        if ((i+index)%23==0) return "missing";
        return names[index];
    }
    Bytes Make(U kind=15) const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(156),rect=p.Space(28),uv=p.Space(16);
        Put(p.raw,8+kind*8,1);p.Link(12+kind*8,pos);
        p.Link(pos+16,rect);p.String(pos+20,"fixture");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);
        Put(p.raw,pos+108,Bits(Opacity()));
        for (U j=0;j<8;++j) p.String(pos+112+4*j,Name(j));
        Put(p.raw,pos+144,Checked());p.Link(pos+148,uv);Put(p.raw,pos+152,Color());
        for (U j=0;j<7;++j) Put(p.raw,rect+4*j,Bounds()[j]);
        for (U j=0;j<4;++j) Put(p.raw,uv+4*j,UV()[j]);
        if (kind==4) {
            U group=p.Space(120);
            Put(p.raw,32,1);p.Link(36,group);
            p.Link(group+16,rect);p.String(group+20,"group");p.String(group+24,"");
            Put(p.raw,group+28,101);Put(p.raw,group+32,1);
            Put(p.raw,group+108,i%5);Put(p.raw,group+116,i%2?9:42);
        }
        return p.Finish();
    }
};
inline Case config{};
inline const std::array<const char*,8> replacement{
    "checked normal","checked down","checked over","checked unavailable",
    "normal","down","over","unavailable"
};
inline bool Event(bool nested,U type,U key,U x,U y) {
    std::printf(" %c%u/%u/%x.%x",nested?'E':'A',type,key,x,y);
    return (config.i+type)%3==2;
}
inline void Data(int state,bool enabled,bool checked,bool pressed) {
    std::printf(" %d.%d%d%d",state,enabled,checked,pressed);
}
template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();
        p.Refresh();
        p.Report();
        p.Finish();
        p.Report();
        p.Render();
        p.Change();
        p.SetState(int(i%6)-1);
        p.Refresh();
        p.Report();
        p.Select(i&4);
        p.Render();
        auto event=[&](U type,U key,float x,float y) {
            bool result=p.Event(type,key,x,y);
            std::printf(" =%d",result);
            Check(result==((config.i+type)%3==2));
        };
        event(2,0,80,72);
        event(5,2,80,72);
        event(5,1,80,72);
        event(4,0,-80,-72);
        event(2,1,80,72);
        p.Report();
        event(7,1,i&8?80:-80,72);
        event(7,1,80,72);
        event(4,0,-80,-72);
        p.Report();
        p.Override();
        p.Refresh();
        p.SetState(2);
        p.Report();
        p.Render();
        p.SetState(1);
        p.SetState(1);
        p.Select(false);
        p.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scenecheck