#include "gsm_pending.h"
#include "../gsmpending_fixture.h"

namespace gsmpending {
using namespace gsmadapter32;
static bool accept;
static bool __cdecl Validate() { std::printf(" validate");return accept; }
static void __cdecl LeaveProvider() { std::printf(" leave"); }
static void __cdecl Joined(U success,U reason) { std::printf(" join%u.%u",success&255,reason); }
static void __cdecl Completion(U ok,U reason,U manager) { Report(ok!=0,reason,manager!=0); }
static void __stdcall AddVoice(U player,U peer) {
    std::printf(" add%u.%u",Word(player+16),reinterpret_cast<Peer*>(peer)->id);
}
static void __stdcall RemoveProvider(U) { std::printf(" provider"); }
static void __stdcall RemoveVoice(U id) { std::printf(" voice%u",id); }
static void __thiscall Send(Peer* self,U msg) {
    Sent(self->id,reinterpret_cast<const char*>(Word(msg)),Word(msg+4)-Word(msg));
}
static U __cdecl Publish() { std::printf(" publish");return 0; }

struct Original {
    Adapter adapter;
    Peer host,peer;
    U manager,slots[9]{};
    explicit Original(Trial t) {
        host.id=0;
        peer.id=1;
        slots[4]=P(reinterpret_cast<void*>(Send));
        peer.vt=host.vt=P(slots);
        accept=t.Accept();
        gsmgame::Record game;
        for (U n=0;n<4;++n) {
            gsmgame::PlayerPair pair{n,{}};
            Word(P(&pair.data)+16)=n+23;
            B(P(&pair.data)+40)=Byte(n);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        manager=Call(0xad5420,{},{P(&game),23});
        Check(Call(0xad4eb0,{0,manager},{1,P(reinterpret_cast<void*>(Joined))})&255);
        Field(0x28)=manager;
        Field(0x88)=23;
        Field(0xc)=t.Phase();
        Field(0x10)=t.Mode();
        B(link+0x14)=t.Report();
        Field(0x40)=t.Installed()?P(reinterpret_cast<void*>(Completion)):0;
        Field(0x174+16)=t.Player();
        adapter.SetPeer(23,P(&host));
        if (t.Duplicate()) adapter.SetPeer(t.Player(),P(&host));
        if (t.Pending()) peer.Pending(timestamp,t.Player(),t.Uid());
    }
    ~Original() {
        Field(0x28)=0;
        Field(0x40)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Connect(Trial) {
        gsmplayer::Message connect(0x6f);
        peer.Deliver(connect);
    }
    void Request(Trial t) {
        gsmplayer::Message m(t.Kind(),t.Kind()==0x83?4:0);
        if (t.Kind()==0x83) Word(P(m.start)+3)=t.Reason();
        if (t.Kind()==0x86 || t.Kind()==0x87) {
            gsmplayer::Record p;
            Word(P(&p)+16)=t.Player();
            gsmplayer::MessageStream stream(m,false);
            stream.Write(P(&p));
        }
        peer.Deliver(m);
    }
    void Disconnect(Trial) { Call(0xaea0a0,{0,0,0,0,link},{P(&peer)}); }
    void Show(Trial t) const {
        Check(peer.Registered(130)==peer.Registered(199) && !peer.Registered(200));
        State(Field(12),B(link+0x224),peer.Registered(130),Field(0xb4),peer.Timed(timestamp),
              peer.Identified(t.Player()),Field(0x98));
        U head=Field(0x4c);
        for (U it=Word(head);it!=head;Call(0xaf4c60,{0,0,P(&it)}))
            std::printf(" p%u.%u",Word(it+12),Word(it+16)==P(&peer));
        U nil=Field(0x94);
        for (U it=Word(nil);it!=nil;it=Word(it)) std::printf(" e%u",Word(it+8));
    }
};
} // namespace gsmpending
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmpending::Publish));
    HookJump(0xb02910,reinterpret_cast<void*>(gsmpending::Validate));
    HookJump(0xb002a0,reinterpret_cast<void*>(gsmpending::LeaveProvider));
    HookJump(0xb02a70,reinterpret_cast<void*>(gsmpending::RemoveProvider));
    HookJump(0xa9adb0,reinterpret_cast<void*>(gsmpending::AddVoice));
    HookJump(0xa9af20,reinterpret_cast<void*>(gsmpending::RemoveVoice));
    return gsmpending::Run<gsmpending::Original>(argc,argv);
}
