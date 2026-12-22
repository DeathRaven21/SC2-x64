#include "gsm_pending.h"
#include "client32.h"
#include "../gsmoutgoing_fixture.h"

namespace gsmoutgoing {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using gsmadapter32::Peer;
using bvser32::Word;
static Trial input;
static U instance;
static Peer* peer;
static U __cdecl Steam() { Create(true);return instance; }
static U __cdecl UDP(U) { Create(false);return instance; }
static Id* __thiscall UserId(void*,Id* result) { *result=input.User();return result; }
static U __cdecl User() {
    static U methods[3]{0,0,P((void*)UserId)},service=P(methods);
    return input.User()?P(&service):0;
}
static U __thiscall Name(U* out) {
    Identity();
    auto value=input.Name();
    auto* copy=static_cast<char*>(std::malloc(value.size()+1));
    std::memcpy(copy,value.c_str(),value.size()+1);
    *out=P(copy);
    return P(out);
}
static bool __stdcall Accept(U flag,U mode,Id session,Id inviter) {
    Offer(flag!=0,Byte(mode),session,inviter);
    return input.Accept();
}
static void __cdecl Notice(U ok,U reason) { Notification(ok&255,reason); }
static void __cdecl Reported(U ok,U reason,U actor) { Result(ok&255,reason,actor!=0); }
static void __thiscall Tx(Peer* p,U m) {
    Sent(p->id,reinterpret_cast<const char*>(Word(m)),Word(m+4)-Word(m));
}
static U __thiscall ConnectId(void*,Id id) { Connect(id,0);return P(peer); }
static U __thiscall ConnectIP(void*,U ip,U port) { Connect(ip,port&65535);return P(peer); }
struct Original {
    gsmadapter32::Adapter adapter;
    U actor=0,previous=Field(0x1c);
    U provider[0x670/4]{},profile[8]{},stats[0x138c/4]{},lan[16]{};
    U connector[19]{},methods[9]{},control[3]{0,1,2},probe[3]{P(connector),0,0};
    Peer remote;
    explicit Original(Trial t) {
        input=t;
        peer=&remote;
        methods[4]=P((void*)Tx);
        peer->vt=P(methods);
        peer->id=1;
        connector[4]=P((void*)ConnectId);
        connector[5]=P((void*)ConnectIP);
        connector[18]=Word(0x134259c+0x48);
        if (t.Live()) {
            probe[1]=P(probe);
            probe[2]=P(control);
        }
        instance=P(probe);
        Field(0x10)=t.Mode();
        Field(0x1c)=P(provider);
        Field(0x20)=t.LAN()?P(lan):0;
        B(P(provider)+0x359)=1;
        Word(P(provider)+0x654)=P(profile);
        B(P(profile)+0x18)=t.Profile();
        profile[4]=P(stats);
        stats[0x1388/4]=Bits(t.Rating(0));
        stats[0xb1c/4]=Bits(t.Rating(1));
        actor=Call(0xad53c0);
        Check(actor);
        Check(Call(0xad4eb0,{0,actor},{1,P((void*)Notice)})&255);
        Field(0x28)=t.Manager()?actor:0;
        Field(12)=t.Busy()?1:0;
        Field(0x40)=P((void*)Reported);
        B(link+0x14)=t.Report();
        B(0x18f2340)=t.Flag();
        B(0x18f60e3)=t.Voice();
    }
    ~Original() {
        Field(0x28)=Field(0x20)=Field(0x40)=0;
        if (Field(0x30)) Call(0x4a6cc0,{link+0x2c});
        Field(0x2c)=Field(0x30)=0;
        Check(control[1]==1 && control[2]==2);
        Field(0x1c)=previous;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    bool Join(Trial t) {
        gsmgame::Record game;
        U g=P(&game);
        Word(g)=U(t.Inviter(9));
        Word(g+4)=U(t.Inviter(9)>>32);
        Word(g+8)=U(t.Session(3));
        Word(g+12)=U(t.Session(3)>>32);
        Word(g+0x38)=t.Address();
        Word(g+0x3c)=0x98765432;
        Word(g+0x40)=t.Host();
        Word(g+0x44)=t.Port();
        B(g+0x1a5)=t.Alt();
        if (t.HasHost()) {
            gsmgame::PlayerPair pair{1,{}};
            Word(P(&pair.data)+16)=t.Host();
            U out[2]{};
            Check(Call(0xadd560,{g+24,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        gsmplayer::Record player;
        U p=P(&player);
        Word(p+16)=1234;
        Word(p+36)=U(t.Team());
        B(p+40)=t.Slot();
        B(p+43)=1;
        // The first argument points to a player. The second is a by-value
        // settings object destroyed by the original callee.
        U args[1+sizeof(game)/4]{p};
        Check(Call(0xa798a0,{0,0,0,0,0,g},{P(args+1)})==P(args+1));
        Regs r{};
        call_orig(0xaeaf00,&r,args,sizeof(args)/4);
        return r.eax&255;
    }
    void Show() {
        U p=link+0x174;
        Player(Word(p)|(Id(Word(p+4))<<32),Word(p+16),B(p+42),B(p+43),B(p+8),B(p+60),clients::String(p+64));
        Options(B(p+40),int(Word(p+36)),Word(p+12),stats[0x1388/4],stats[0xb1c/4]);
        State(Field(12),Field(0x88),Field(0xb4),peer->Timed(now),peer->Registered(0x6f),
              Field(0x30) && control[1],B(link+0x224),Word(actor+0x29c));
    }
    void ConnectLobby(Id id) { Call(0xaead10,{},{U(id),U(id>>32)}); }
    void Send() { if (peer->Registered(0x6f)) { gsmplayer::Message m(0x6f);peer->Deliver(m); } }
    void Failure() { Call(0xaeae60); }
};
} // namespace gsmoutgoing

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    clients::ticks=gsmoutgoing::now;
    gsmadapter32::Prepare();
    HookJump(0x4ae830,reinterpret_cast<void*>(gsmoutgoing::Steam));
    HookJump(0x4b92e0,reinterpret_cast<void*>(gsmoutgoing::UDP));
    SetImport(0x10c5b30,reinterpret_cast<void*>(gsmoutgoing::User));
    HookJump(0xb02e40,reinterpret_cast<void*>(gsmoutgoing::Name));
    HookJump(0xb002a0,reinterpret_cast<void*>(gsmoutgoing::Leave));
    HookJump(0xaffd30,reinterpret_cast<void*>(gsmoutgoing::Accept));
    return gsmoutgoing::Run<gsmoutgoing::Original>(argc,argv);
}
