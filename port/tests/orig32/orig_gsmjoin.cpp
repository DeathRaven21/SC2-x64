#include "gsm_pending.h"
#include "../gsmjoin_fixture.h"

namespace gsmjoin {
using namespace gsmadapter32;
static Trial trial;
static U __thiscall RemoteAddress(Peer* peer) { return Address(peer->id); }
static U __thiscall RemotePort(Peer* peer) { return Port(peer->id); }
static U __thiscall RemoteId(Peer* peer,U out) {
    auto id=PlatformId(peer->id);
    std::memcpy(reinterpret_cast<void*>(out),&id,sizeof id);
    return out;
}
static void __thiscall Send(Peer* peer,U message) {
    Sent(peer->id,reinterpret_cast<const char*>(Word(message)),Word(message+4)-Word(message));
}
static void __thiscall Drop(Peer* peer) { std::printf(" drop%u",peer->id); }
static void __cdecl Added(U p) { Player(Word(p+16),Word(p+36),B(p+40),B(p+53)); }
static bool __cdecl CheckPlayer(U p,U* reason) {
    Word(p+36)=5;
    return Gate(Word(p+16),*reason,trial.Case()!=6);
}
static void __cdecl Changed() { std::printf(" changed"); }
static void __cdecl Leave() { std::printf(" leave"); }
static bool __cdecl Validate() { std::printf(" validate");return trial.Case()!=8; }
static void __stdcall AddVoice(U p,U endpoint) {
    std::printf(" add%u.%u",Word(p+16),reinterpret_cast<Peer*>(endpoint)->id);
}
static void __thiscall Publish(void* game,U) { std::printf(" publish%u",Word(P(game)+32)); }
static void __cdecl Completed(U success,U reason,U s) { gsmpending::Report(success,reason,s!=0); }

struct Original {
    Adapter adapter;
    U slots[9]{},manager;
    Peer peers[6];
    explicit Original(Trial t) {
        trial=t;
        slots[0]=P(reinterpret_cast<void*>(RemoteAddress));
        slots[1]=P(reinterpret_cast<void*>(RemotePort));
        slots[4]=P(reinterpret_cast<void*>(Send));
        slots[7]=P(reinterpret_cast<void*>(Drop));
        slots[8]=P(reinterpret_cast<void*>(RemoteId));
        for (U j=0;j<6;++j) { peers[j].vt=P(slots);peers[j].id=j; }
        gsmgame::Record game;
        U g=P(&game);
        Word(g)=t.Id();
        Word(g+8)=t.Id()+1;
        B(g+16)=t.CheckFirst();
        B(g+0x1b7)=t.CheckSecond();
        B(g+0x24)=Byte(t.Limit());
        B(g+0x25)=Byte(t.Count());
        B(g+0x80)=8;
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+16)=t.Existing(j);
            B(p+40)=B(p+53)=Byte(j);
            B(p+42)=1;
            U result[2]{};
            Check(Call(0xadd560,{g+24,0,0,0,P(result)},{P(&pair)})==P(result));
            if (j) adapter.SetPeer(t.Existing(j),P(&peers[j]));
        }
        if (t.Case()==3 && t.Count()==1) adapter.SetPeer(t.Existing(1),P(&peers[1]));
        manager=Call(0xad5420,{},{g,0});
        Check(manager);
        auto add=[&](U kind,auto fn) {
            Check(Call(0xad4eb0,{0,manager},{kind,P(reinterpret_cast<void*>(fn))})&255);
        };
        add(2,Added);
        add(7,Changed);
        add(12,CheckPlayer);
        Field(0x28)=manager;
        Field(0xc)=t.Case()==1?2:1;
        Field(0x10)=t.Mode();
        Field(0x40)=P(reinterpret_cast<void*>(Completed));
        Word(Field(0x1c))=t.Case()==2?2:3;
        if (t.Case()!=0) peers[5].Pending(timestamp,10,true);
    }
    ~Original() {
        Field(0x28)=Field(0x40)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Join(Trial t) {
        gsmplayer::Record player;
        U p=P(&player);
        Word(p+16)=t.Candidate();
        B(p+8)=t.CheckFirst()!=(t.Case()==4);
        B(p+0x3c)=t.CheckSecond()!=(t.Case()==5);
        auto name=t.Name();
        Call(0x405770,{0,p+64},{P(name.data()),U(name.size())});
        gsmplayer::Message m(0x82);
        {
            gsmplayer::MessageStream stream(m,false);
            stream.Write(p);
        }
        peers[5].Deliver(m);
    }
    void Show() {
        std::printf(" result%u.%u.%u.%u.%u",Field(12),Field(0x50),Field(0xb4),Field(0x98),Word(manager+0x38));
        U head=Word(manager+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) Added(it+16);
    }
};
} // namespace gsmjoin
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xb02910,reinterpret_cast<void*>(gsmjoin::Validate));
    HookJump(0xa9adb0,reinterpret_cast<void*>(gsmjoin::AddVoice));
    HookJump(0xb019b0,reinterpret_cast<void*>(gsmjoin::Publish));
    HookJump(0xb002a0,reinterpret_cast<void*>(gsmjoin::Leave));
    return gsmjoin::Run<gsmjoin::Original>(argc,argv);
}
