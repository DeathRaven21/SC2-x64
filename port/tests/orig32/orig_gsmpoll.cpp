#include "gsm_pending.h"
#include "client32.h"
#include "../gsmpoll_fixture.h"

namespace gsmpoll {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using gsmadapter32::Peer;
using bvser32::Word;
static Peer* incoming;
static Trial trial;
static U next;
static float __thiscall Age(Peer* p) { return trial.Age(p->id-11); }
static void __thiscall Sent(Peer* p,U m) {
    Send(p->id,reinterpret_cast<const char*>(Word(m)),Word(m+4)-Word(m));
}
static U __thiscall Name(Peer*,U out) {
    Word(out+24)=15;
    Word(out+20)=7;
    std::memcpy(reinterpret_cast<char*>(out+4),"offline",8);
    return out;
}
static void __thiscall Drop(Peer* p) { Disconnect(p->id); }
static bool __thiscall HasId(void*,std::uint64_t* id) {
    *id=0x9012345600000000ULL+next;
    return next<trial.Arrival();
}
static bool __thiscall HasIP(void*,U* ip,unsigned short* port) {
    *ip=0x12340000+next;
    *port=static_cast<unsigned short>(5010+next);
    return next<trial.Arrival();
}
static U __thiscall TakeId(void*,std::uint64_t id) {
    auto& p=incoming[next++];
    Accept(p.id,id,0);
    return P(&p);
}
static U __thiscall TakeIP(void*,U ip,U port) {
    auto& p=incoming[next++];
    Accept(p.id,ip,port&65535);
    return P(&p);
}
static void __thiscall Update(void*,float seconds) { Provider(seconds); }
static void __stdcall Voice(U id) { Mute(id); }
static void __thiscall Remove(void* player,U) { Removed(Word(P(player)+16)); }
static void __cdecl JoinedResult(U ok,U reason) { Joined(ok&255,reason); }
static void __cdecl Result(U ok,U reason,U) { Report(ok&255,reason); }
static void __thiscall PlayerNotice(void*,U id) { Notice(id); }
static void __stdcall NewPeer(U,U id) { Established(id); }
static void __stdcall VoiceUpdate(U self) { Check(self==0x18f0b38);VoiceTick(); }
static void __thiscall ManagerUpdate(U self,float dt) { Check(self==Field(0x28));ManagerTick(dt); }
static void __thiscall Publish(void*,U) {}
struct Original {
    gsmadapter32::Adapter adapter;
    Peer peers[8];
    U provider[0x670/4]{},old=Field(0x1c),actor=0;
    U methods[9]{},connector[14]{},object=P(connector),control[3]{0,1,2};
    U vt[32]{},oldVT=0;
    explicit Original(Trial t) {
        B(0x18f0c18)=t.Report();
        trial=t;
        incoming=peers+6;
        next=0;
        for (U j=0;j<8;++j) {
            peers[j].vt=P(methods);
            peers[j].id=11+j;
        }
        methods[3]=P((void*)Age);
        methods[4]=P((void*)Sent);
        methods[6]=P((void*)Name);
        methods[7]=P((void*)Drop);
        connector[6]=P((void*)HasId);
        connector[7]=P((void*)HasIP);
        connector[8]=P((void*)TakeId);
        connector[9]=P((void*)TakeIP);
        connector[13]=P((void*)Poll);
        if (t.Active()) { Field(0x2c)=P(&object);Field(0x30)=P(control); }
        provider[0]=t.Ready()?3:0;
        B(P(provider)+0x359)=t.Callbacks();
        Field(0x1c)=P(provider);
        Field(0x10)=t.Mode();
        Field(0x88)=11;
        Field(0x40)=P((void*)Result);
        B(link+0x14)=t.Report();
        gsmgame::Record game;
        for (U j=0;j<4;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+16)=j==3?22:11+j;
            B(p+40)=Byte(j);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Field(0x28)=actor=Call(0xad5420,{},{P(&game),22});
        Check(actor);
        if (t.Active()) {
            oldVT=Word(actor);
            std::memcpy(vt,reinterpret_cast<void*>(oldVT),sizeof vt);
            vt[0x30/4]=P((void*)ManagerUpdate);
            Word(actor)=P(vt);
        }
        Check(Call(0xad4eb0,{0,actor},{1,P((void*)JoinedResult)})&255);
        Check(Call(0xad4eb0,{0,actor},{5,P((void*)Lost)})&255);
        Field(12)=t.Phase();
        if (t.Phase()==3) {
            Field(12)=2;
            peers[0].Pending(now,0,false);
            gsmplayer::Message m(0x84);
            {
                gsmplayer::MessageStream out(m,false);
                for (U n=0;n<32;n+=8) Call(0xb83460,{0,P(&out)},{22u>>n});
                Call(0xaecd50,{P(&game)},{link,P(&out)});
            }
            peers[0].Deliver(m);
        }
        Check(Field(12)==t.Phase());
        for (U j=t.Phase()==3?1u:0u;j<t.Count();++j)
            gsmadapter32::Adapter::SetPeer(11+j,P(&peers[j]));
        for (U j=0;j<t.Pending();++j) peers[3+j].Pending(t.Since(j),63+j,t.HasId(j));
        Field(0x21c)=Bits(t.Duration());
        Field(0x220)=U(t.Rate());
        Call(0xaf1010,{t.Notice()});
    }
    ~Original() {
        if (oldVT) Word(actor)=oldVT;
        B(0x18f0c18)=0;
        Field(0x1c)=old;
        Field(0x28)=Field(0x2c)=Field(0x30)=Field(0x40)=0;
        Check(control[1]==1 && control[2]==2);
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    void Step(Trial t) {
        Call(0xaef0f0,{},{Bits(t.Seconds())});
        State(Field(12),Field(0xb4),Field(0x50),Word(actor+0x38),B(link+0x224),
              *reinterpret_cast<float*>(link+0x21c));
        for (U i=3;i<8;++i)
            std::printf(" %u%u",peers[i].Timed(i>=6?now:t.Since(i-3)),peers[i].Identified(60+i));
        Check(!Field(0x98) && Field(0x9c)==~0u);
    }
};
} // namespace gsmpoll
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    clients::ticks=gsmpoll::now;
    gsmadapter32::Prepare();
    HookJump(0xb0b200,reinterpret_cast<void*>(gsmpoll::Update));
    HookJump(0xb02a70,reinterpret_cast<void*>(gsmpoll::Remove));
    HookJump(0xb019b0,reinterpret_cast<void*>(gsmpoll::Publish));
    HookJump(0xa9af20,reinterpret_cast<void*>(gsmpoll::Voice));
    HookJump(0xadbfc0,reinterpret_cast<void*>(gsmpoll::PlayerNotice));
    HookJump(0xa9b670,reinterpret_cast<void*>(gsmpoll::VoiceUpdate));
    HookJump(0xa9a950,reinterpret_cast<void*>(gsmpoll::NewPeer));
    HookJump(0xafe380,reinterpret_cast<void*>(gsmpoll::Refresh));
    SetImport(0x10c5b40,reinterpret_cast<void*>(gsmpoll::RunCallbacks));
    return gsmpoll::Run<gsmpoll::Original>(argc,argv);
}
