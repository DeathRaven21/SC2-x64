#include "child_probe.h"
#include "fresh_script.h"
#include "ai_marker.h"
#include "../scenariolua_fixture.h"

namespace scenariolua {
static void Play(U sim,const Trial& d) {
    auto previous=Word(sim+0x920);
    Word(sim+0x920)=d.tick;
    Run(d.probe);
    U global=Call(0x89d960,{sim});
    Verify(global==Word(sim+0x8f8));
    Show(global?1:0);
    if (global) Show(Word(global+0xa8));
    U map=Word(sim+0x8d0);
    for (unsigned i=0;i<4;++i) Show(Word(map+8+4*i));
    script32::ChildProbe(attached,"childMarker()");
    Word(sim+0x920)=previous;
    // The GetFocusArmy binder inlines this body. Check the separate
    // callable instance against an independently derived one-based index.
    Verify(Call(0x8974c0,{0,0,0,0,attached})==1);
    auto L=State(attached);
    auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
    Verify(text && text==std::to_string(d.focusArmy==~0u ? -1 : int(d.focusArmy+1)));
    Call(0x426690,{},{L,1});
    Call(0x46f8c0,{},{L,P("elapsed")});
    auto time=Word(L+0x20);
    Verify(Word(time-8)==3);
    Show(Word(time-4));
    Call(0x426690,{},{L,1});
    for (char c='0';c<='9';++c) {
        char name[]={'r',c,0};
        Call(0x46f8c0,{},{L,P(name)});
        auto top=Word(L+0x20);
        Verify(Word(top-8)==3);
        Show(Word(top-4));
        Call(0x426690,{},{L,1});
    }
    for (char c='1';c<='4';++c) {
        char name[]={'q',c,0};
        Call(0x46f8c0,{},{L,P(name)});
        auto top=Word(L+0x20);
        Verify(Word(top-8)==3);
        Show(Word(top-4));
        Call(0x426690,{},{L,1});
    }
    Show(Call(0x4114a0,{0,0,Word(sim+0x924)}));
    for (U i=0;i<d.count;++i) {
        U army=Word(Word(sim+0x938)+4*i);
        Show(Word(army+0x1ec));Show(Word(army+0x1f0));
        Name(reinterpret_cast<const char*>(Call(0x80b690,{0,army})));
    }
    marker32::Markers out;
    Call(0x914490,{0,Word(sim+0x8f4),0,0,0,P(&out)},{d.kind});
    for (auto* p=out.begin;p!=out.end;++p) {
        aimarker::Print(p->x,p->y,p->z);Name(p->name.c_str());
    }
}
} // namespace scenariolua

int main(int argc,char** argv) {
    return freshscript::Cases<scenariolua::Trial>(argc,argv,
        {0x1083d40,0xb661b0,0x1066630,0x81e370,0x81e500,0x81e680,0x81e7c0,0x81e880,
         0x81e9e0,0x81eab0,0x893240,0x10800c0,0x10800d0,0x10801a0,0x10801b0,0x10801c0,0x10801d0,
         0x1080230,0x1080240,0x1080250,0x1080260,0x1080270,0x1080300,0x1080320,0x1080330},scenariolua::Play);
}
