#include "gsm_game.h"
#include "../gsmsubmit_fixture.h"
#include <windows.h>

namespace gsmsubmit {
using bvser32::Word;
static U current;
static Byte& B(U address) { return *reinterpret_cast<Byte*>(address); }
static Player Read(U p) { return {Word(p+16),int(Word(p+36)),B(p+40),bool(B(p+42))}; }
static void Make(U addr,Player p) {
    Word(addr+16)=p.id;
    Word(addr+36)=p.team;
    B(addr+40)=p.slot;
    B(addr+42)=p.human;
}
static void Make(U base,Trial t,bool incoming) {
    Word(base+20)=t.Option(incoming);
    for (U j=0;j<t.Size(incoming);++j) {
        auto p=t.Entry(incoming,j);
        gsmgame::PlayerPair pair{p.slot,{}};
        Make(P(&pair.data),p);
        U result[2]{};
        Check(Call(0xadd560,{base+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
    }
}
static void Display(U game) {
    std::printf(" [%u",Word(game+20));
    U head=Word(game+0x1c);
    for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) {
        std::printf(" #%u",B(it+12));
        Read(it+16).Display();
    }
    std::printf("]");
}
static void __cdecl Changed() { std::printf(" changed"); }
static void __cdecl Message(const char*,...) {}
static U __cdecl Publish() { std::printf(" publish"); Display(current+0x18); return 0; }
static U __stdcall SendGame(U g,U who) { std::printf(" sendG%u",who); Display(g);return 0; }
static U __stdcall SendPlayer(U p,U who) { std::printf(" sendP%u",who); Read(p).Display();return 0; }
struct Original {
    explicit Original(Trial t) {
        gsmgame::Record g;
        Make(P(&g),t,false);
        current=Call(0xad5420,{},{P(&g),t.Local()});
        Check(current);
        if (t.Guest()) {
            gsmplayer::Record local;
            Make(P(&local),t.Entry(false,0));
            Check(Call(0xad5d30,{0,current},{P(&g),P(&local)})&255);
        }
        Check(Call(0xad4eb0,{0,current},{7,P(reinterpret_cast<void*>(Changed))})&255);
    }
    ~Original() { Call(bvser32::Slot(current,2),{0,current},{1});current=0; }
    bool Submit(Trial t) {
        gsmgame::Record g;
        gsmplayer::Record p;
        Make(P(&g),t,true);
        Make(P(&p),t.Proposed());
        switch (t.i%4) {
            case 0: return Call(0xad6760,{0,current},{P(&g),t.Source()})&255;
            case 1: return Call(0xad65f0,{0,current},{P(&p),t.Source()})&255;
            case 2: return Call(0xad9230,{0,current},{P(&g)})&255;
            default: return Call(0xad9140,{0,P(&p),current})&255;
        }
    }
    void Show() { Display(current+0x18); }
};
} // namespace gsmsubmit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmsubmit::Message));
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmsubmit::Publish));
    HookJump(0xaebb60,reinterpret_cast<void*>(gsmsubmit::SendGame));
    HookJump(0xaeb9f0,reinterpret_cast<void*>(gsmsubmit::SendPlayer));
    return gsmsubmit::Run<gsmsubmit::Original>(argc,argv);
}
