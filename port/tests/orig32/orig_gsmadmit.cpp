#include "gsm_game.h"
#include "../gsmadmit_fixture.h"
#include <windows.h>

namespace admission {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
static Player Read(U p) {
    return {Word(p+16),int(Word(p+36)),B(p+40),B(p+53),bool(B(p+42)),bool(B(p+43))};
}
static void Write(U p,const Player& v) {
    Word(p+16)=v.id;
    Word(p+36)=U(v.team);
    B(p+40)=v.slot;
    B(p+53)=v.start;
    B(p+42)=v.human;
    B(p+43)=v.observer;
}
template<U N> static bool __cdecl Inspect(U value,U* reason) {
    auto p=Read(value);
    bool ok=Gate(p,*reason,N);
    Write(value,p);
    return ok;
}
static void __cdecl Added(U value) {
    std::printf(" added");
    Read(value).Print();
}
static void __cdecl Message(const char*,...) {}
struct Original {
    gsmplayer::Record candidate;
    U s;
    explicit Original(Trial t) {
        gsmgame::Record g;
        U base=P(&g);
        B(base+0x24)=t.Limit();
        B(base+0x25)=t.Humans();
        B(base+0x80)=t.Starts();
        B(base+0x154)=t.Spectators();
        for (U j=0;j<t.Players();++j) {
            auto p=t.Entry(j);
            gsmgame::PlayerPair pair{p.slot,{}};
            Write(P(&pair.data),p);
            U result[2]{};
            Check(Call(0xadd560,{base+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Write(P(&candidate),t.Candidate());
        s=Call(0xad5420,{},{base,t.Candidate().id});
        Check(s);
        if (t.Prepare()) Check(Call(0xad5d30,{0,s},{base,P(&candidate)})&255);
        if (t.Gate()) for (auto f:{Inspect<1>,Inspect<2>,Inspect<3>})
            Check(Call(0xad4eb0,{0,s},{12,P(reinterpret_cast<void*>(f))})&255);
        Check(Call(0xad4eb0,{0,s},{2,P(reinterpret_cast<void*>(Added))})&255);
    }
    ~Original() { Call(bvser32::Slot(s,2),{0,s},{1}); }
    bool Enter(Trial t,U& reason) {
        return Call(t.Direct()?0xad8a30:0xad8610,{0,s},{P(&candidate),P(&reason)})&255;
    }
    void Show() {
        Read(P(&candidate)).Print();
        std::printf(" =%u.%d.%u",B(s+0x298),int(Word(s+0x29c)),B(s+0x3d));
        U head=Word(s+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) {
            std::printf(" #%u",B(it+12));
            Read(it+16).Print();
        }
    }
};
} // namespace admission
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(admission::Message));
    return admission::Run<admission::Original>(argc,argv);
}
