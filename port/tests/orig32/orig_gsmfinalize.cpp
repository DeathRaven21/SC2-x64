#include "gsm_pending.h"
#include "../gsmfinalize_fixture.h"

namespace gsmfinalize {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using gsmadapter32::Peer;
using bvser32::Word;
static void __thiscall Send(Peer* p,U m) {
    Sent(p->id,reinterpret_cast<const void*>(Word(m)),Word(m+4)-Word(m));
}
static float __thiscall LatencyOf(Peer* p) { return Ping(p->id); }
static void __thiscall Publish(void* g,U) { std::printf(" publish%u",Word(P(g)+32)); }
struct Original {
    gsmadapter32::Adapter adapter;
    U methods[9]{},actor=0;
    Peer peers[3];
    explicit Original(Trial t) {
        gsmgame::Record game;
        B(P(&game)+0x1b4)=t.Ready();
        for (U j=0;j<3;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+16)=11+j;
            B(p+40)=Byte(j);
            B(p+42)=t.Human(j);
            B(p+46)=t.Final(j);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Field(0x10)=t.Mode();
        actor=Call(0xad5420,{},{P(&game),11});
        Check(actor);
        Check(Call(0xad4eb0,{0,actor},{7,P((void*)Changed)})&255);
        if (t.Attached()) Field(0x28)=actor;
        Field(12)=t.Phase();
        methods[2]=P((void*)LatencyOf);
        methods[4]=P((void*)Send);
        for (U j=0;j<t.Count();++j) {
            peers[j].vt=P(methods);
            peers[j].id=11+j;
            gsmadapter32::Adapter::SetPeer(11+j,P(&peers[j]));
        }
    }
    ~Original() {
        Field(0x28)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    void CheckLock() { Check((Call(0xaeacb0,{link})&255) && (Call(0xaeace0,{link})&255)); }
    U Latency(U id) { return CallSSE(0xaec750,{},{id}); }
    void Request() { Check(Call(0xaec500)&255); }
    void Cancel(Trial t) {
        gsmplayer::Record p;
        Word(P(&p)+16)=t.Target();
        B(P(&p)+46)=1;
        Call(0xaec310,{},{P(&p)});
    }
    void Show() {
        std::printf(" =%u.%u",Field(12),B(actor+0x18+0x1b4));
        U nil=Word(actor+0x34),node=Word(nil);
        while (node!=nil) {
            std::printf(".%u",B(node+0x3e));
            Call(0xa7c7d0,{0,0,P(&node)});
        }
    }
};
} // namespace gsmfinalize

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xb019b0,reinterpret_cast<void*>(gsmfinalize::Publish));
    return gsmfinalize::Run<gsmfinalize::Original>(argc,argv);
}
