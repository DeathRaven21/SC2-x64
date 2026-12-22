#pragma once
#include "labelinit_fixture.h"
#include "editdraw_fixture.h"

namespace listdraw {
using labelinit::U;
using labelinit::Bits;
using labelinit::setup;
using labelinit::State;
using labelinit::Acquire;
using editdraw::Quad;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"listdraw line %d\n",line); std::abort(); }
}
struct Case : labeldraw::Case {
    U SelectedFlag() const { return i%3; }
    U HoverFlag() const { return i/3%3; }
    int Selected() const { return int(i*13%9)-1; }
    int Hover() const { return i%4?int(i*7%10)-1:Selected(); }
    int Start() const { return int(i*19%7); }
    float HeightOf(U id) const { return id==1?13.4f:18.125f; }
    float AscentOf(U id) const { return id==1?11.7f:13.875f; }
    float LeadingOf(U id) const { return id==1?.79f:2.125f; }
    const char* Key() const {
        return i%11?i&1?"title":"body":i%7?"broken":"No such font";
    }
    U Color(unsigned slot) const { return Tint()+slot*0x14022415u; }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(144),rect=p.Space(28);
        Put(p.raw,64,1);p.Link(68,pos);
        p.Link(pos+16,rect);p.String(pos+20,"list");p.String(pos+24,"");
        Put(p.raw,rect,U(Left()));Put(p.raw,rect+4,U(Right()));
        Put(p.raw,rect+8,U(Top()));Put(p.raw,rect+12,U(Top()+Height()));
        Put(p.raw,pos+28,7);Put(p.raw,pos+32,1);
        p.String(pos+108,Key());
        Put(p.raw,pos+112,SelectedFlag());Put(p.raw,pos+116,HoverFlag());
        for (U j=0;j<6;++j) Put(p.raw,pos+120+4*j,Color(j));
        return p.Finish();
    }
};
inline void Emit(const char* line,float x,float y,U color,float limit) {
    labeldraw::Emit(line,x,y,color);
    std::printf(":%08x",Bits(limit));
}
inline void Metrics(int selected,int hover,unsigned first,U height,U ascent) {
    std::printf(" %d,%d,%u:%08x.%08x",selected,hover,first,height,ascent);
}
template<class Probe> int Run(int argc,char** argv) {
    (void)&uiscene::Generate;
    auto n=argc>1?U(std::atoi(argv[1])):256;
    Probe host;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        host.Open(Case{{i}});
        host.Report();host.Draw();host.Report();
        for (const char* key:{"alias","No such key","title","broken"}) {
            host.Bind(key);
            host.Report();host.Draw();
        }
        host.Close();
        std::puts("");
    }
    return 0;
}
} // namespace listdraw