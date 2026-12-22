#pragma once
#include "uiscene_fixture.h"
#include "float_fixture.h"

namespace labelinit {
using U=std::uint32_t;
using floats::Bits;
constexpr auto setup=R"(
function fill(env)
    env.Fonts_US = {
        body={family="Ordinary text face",size=17},
        title={family="Title",size=25},
        alias={family="Ordinary text face",size=17},
        broken={family="Missing typeface",size=8},
    }
end
function LOC(text) return "Translated "..text end
)";
inline void Check(bool ok) { if (!ok) std::abort(); }
inline unsigned Acquire(int size,const char* name) {
    std::printf(" (%s)%d",name,size);
    if (!std::strcmp(name,"Missing typeface")) return 0;
    return size==17?1:2;
}
inline float Measure(const char* name) {
    std::printf(" %u",unsigned(std::strlen(name)));
    return float(std::strlen(name))*3.75f;
}
struct Case {
    U i;
    const char* Key() const { return i&1?"body":"title"; }
    const char* Input() const { return i%5==2?"":"Interface label with a few words."; }
    U Localize() const { return i%3; }
    U Wrap() const { return i&2; }
    U Width() const { return 12+i%140; }
    U Color() const { return 0x9ff7730+i*15779917u; }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(148),rect=p.Space(28);
        Put(p.raw,48,1);p.Link(52,pos);
        p.Link(pos+16,rect);p.String(pos+20,"label");p.String(pos+24,"");
        Put(p.raw,rect+4,Width());Put(p.raw,rect+12,600);
        Put(p.raw,pos+28,7);Put(p.raw,pos+32,1);
        p.String(pos+108,Key());p.String(pos+112,Input());
        Put(p.raw,pos+116,Color());Put(p.raw,pos+140,Wrap());Put(p.raw,pos+144,Localize());
        return p.Finish();
    }
};
inline void State(const char* key,const char* face,int size,U id,U refs1,U refs2) {
    std::printf(" [%s:%s/%d,%u,%u/%u]",key,face,size,id,refs1,refs2);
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
} // namespace labelinit