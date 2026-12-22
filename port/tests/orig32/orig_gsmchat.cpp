#include "gsm_pending.h"
#include "client32.h"
#include "../gsmchat_fixture.h"

namespace gsmchat {
using gsmadapter32::Peer;
using gsmadapter32::Field;
using gsmadapter32::B;
using bvser32::Word;
static void __thiscall Tx(Peer* p,U m) {
    Sent(p->id,reinterpret_cast<const char*>(Word(m)),Word(m+4)-Word(m));
}
static void __thiscall Drop(Peer*) {}
static U __thiscall Clients(U session) { Request();return Word(session+4); }
struct Original {
    gsmadapter32::Adapter adapter;
    U methods[9]{},table[4]{},session[2]{},actor=0;
    Peer wires[3],peers[3];
    clients::Host clients{4,1,true};
    explicit Original(Trial t) {
        methods[4]=P((void*)Tx);
        methods[7]=P((void*)Drop);
        Call(0x5ddf70,{0,clients.m},{P("local"),0,71,1});
        for (U j=0;j<3;++j) {
            wires[j].vt=peers[j].vt=P(methods);
            wires[j].id=peers[j].id=72+j;
            Call(0x5de080,{0,clients.m},{P("remote"),1+j,72+j,11+j,P(&wires[j])});
        }
        table[3]=P((void*)Clients);
        session[0]=P(table);
        session[1]=t.HasClients()?clients.m:0;
        Word(0x18f0698)=t.Active()?P(session):0;
        gsmgame::Record game;
        for (U j=0;j<5;++j) {
            gsmgame::PlayerPair pair{t.Slot(j),{}};
            U p=P(&pair.data);
            Word(p+16)=71+j;
            Word(p+36)=U(t.Team(j));
            B(p+40)=t.Slot(j);
            if (!j) {
                auto name=t.PlayerName();
                Call(0x405770,{0,p+64},{P(name.data()),U(name.size())});
            }
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        actor=Call(0xad5420,{},{P(&game),71});
        Check(actor);
        Field(0x28)=t.HasManager()?actor:0;
        Field(0x88)=72;
        Field(0x10)=2;
        Field(12)=t.Phase();
        if (t.Phase()==3) {
            Field(12)=2;
            peers[0].Pending(3072,0,false);
            gsmplayer::Message m(0x84);
            {
                gsmplayer::MessageStream out(m,false);
                for (U j=0;j<32;j+=8) Call(0xb83460,{0,P(&out)},{71u>>j});
                Call(0xaecd50,{P(&game)},{gsmadapter32::link,P(&out)});
            }
            peers[0].Deliver(m);
        }
        Check(Field(12)==t.Phase());
        for (U j=t.Phase()==3?1u:0u;j<t.Peers();++j)
            gsmadapter32::Adapter::SetPeer(72+j,P(&peers[j]));
    }
    ~Original() {
        Word(0x18f0698)=Field(0x28)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    bool Send(Trial t,const char* text) {
        U payload=P(text);
        if (t.Wrapper()) return Call(0xad8420,{0,t.Channel(),P(&payload)})&255;
        return Call(0xaec880,{},{P(&payload),t.Channel()})&255;
    }
    bool Direct(U target,const char* text) {
        U payload=P(text);
        return Call(0xaecbe0,{},{target,P(&payload)})&255;
    }
};
} // namespace gsmchat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    gsmadapter32::Prepare();
    return gsmchat::Run<gsmchat::Original>(argc,argv);
}
