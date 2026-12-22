#include "gsm_pending.h"
#include "../gsmjoined_fixture.h"

namespace gsmjoined {
using namespace gsmadapter32;
static U manager;
static Peer* remote;
static bool valid;
static BOOL WINAPI Ticks(LARGE_INTEGER* r) { r->QuadPart=timestamp;return TRUE; }
static void __thiscall Send(Peer* peer,U message) {
    Sent(peer->id,reinterpret_cast<const char*>(Word(message)),Word(message+4)-Word(message));
}
static U __thiscall Connect(void*,U a,U p) { Endpoint(true,a,p&65535);return P(remote); }
static U __thiscall Accept(void*,U a,U p) { Endpoint(false,a,p&65535);return P(remote); }
static U __thiscall ConnectId(void*,unsigned long long id) { Endpoint(true,id,0);return P(remote); }
static U __thiscall AcceptId(void*,unsigned long long id) { Endpoint(false,id,0);return P(remote); }
static U __cdecl CreateManager() { std::printf(" create");return manager; }
static bool __cdecl Validate() { std::printf(" validate");return valid; }
static void __stdcall AddVoice(U p,U ep) {
    std::printf(" voice%u.%u",Word(p+16),reinterpret_cast<Peer*>(ep)->id);
}
static void __stdcall RemoveVoice(U id) { std::printf(" mute%u",id); }
static void __stdcall RemoveProvider(U) { std::printf(" remove"); }
static void __stdcall JoinedProvider(U,U actor) { Check(manager==actor);std::printf(" provider"); }
static void __cdecl Result(U success,U reason,U actor) { gsmpending::Report(success,reason,actor!=0); }
static void __cdecl Joined(U success,U reason) { std::printf(" joined%u.%u",success&255,reason); }
static void __cdecl Lost() { std::printf(" lost"); }
static bool __stdcall Launch(U) { std::printf(" launch");return true; }
static bool __thiscall Start(void* actor) { Check(P(actor)==manager);std::printf(" start");return true; }
struct Original {
    Adapter adapter;
    Peer host,peer;
    U slots[9]{},connectorTable[10]{},connector[1]{},control[3]{0,1,2};
    explicit Original(Trial t) {
        valid=t.Validate();
        slots[4]=P(reinterpret_cast<void*>(Send));
        host.vt=peer.vt=P(slots);
        host.id=0;peer.id=1;remote=&peer;
        connectorTable[4]=P(reinterpret_cast<void*>(ConnectId));
        connectorTable[5]=P(reinterpret_cast<void*>(Connect));
        connectorTable[8]=P(reinterpret_cast<void*>(AcceptId));
        connectorTable[9]=P(reinterpret_cast<void*>(Accept));
        connector[0]=P(connectorTable);
        if (t.Connector()) { Field(0x2c)=P(connector);Field(0x30)=P(control); }
        manager=Call(0xad53c0);
        Check(manager);
        Check(Call(0xad4eb0,{0,manager},{1,P(reinterpret_cast<void*>(Joined))})&255);
        Check(Call(0xad4eb0,{0,manager},{5,P(reinterpret_cast<void*>(Lost))})&255);
        Field(0x28)=t.Attached()?manager:0;
        Field(0x24)=P(reinterpret_cast<void*>(CreateManager));
        Field(0x40)=t.Report()?P(reinterpret_cast<void*>(Result)):0;
        Field(0x88)=t.Host();
        Field(0xc)=2;
        Field(0x10)=t.Mode();
        if (t.Pending()) host.Pending(timestamp,t.Host(),true);
    }
    ~Original() {
        Field(0x24)=Field(0x28)=Field(0x2c)=Field(0x30)=Field(0x40)=0;
        Check(control[1]==1 && control[2]==2);
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Join(Trial t) {
        gsmgame::Record game;
        for (U j=0;j<2;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+16)=j?t.Local():t.Host();
            B(p+40)=Byte(j);
            U result[2]{};
            Check(Call(0xadd560,{P(&game)+24,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        gsmplayer::Message m(0x84);
        {
            gsmplayer::MessageStream out(m,false);
            U id=t.Local();
            for (U n=0;n<32;n+=8) Call(0xb83460,{0,P(&out)},{(id>>n)&255});
            Call(0xaecd50,{P(&game)},{link,P(&out)});
        }
        host.Deliver(m);
    }
    void Advertise(Trial t) {
        gsmplayer::Record p;
        Word(P(&p)+16)=t.Remote();
        gsmplayer::Message message(0x85);
        {
            gsmplayer::MessageStream out(message,false);
            out.Write(P(&p));
            auto write=[&](unsigned long long value,U width) {
                for (U n=0;n<width;n+=8) Call(0xb83460,{0,P(&out)},{U(value>>n)&255});
            };
            if (t.Mode()==3) write(platform,64);
            else { write(addr,32);write(port,16); }
        }
        host.Deliver(message);
        if (peer.Registered(0x6f)) {
            gsmplayer::Message connect(0x6f);
            peer.Deliver(connect);
        }
    }
    void Finish(Trial t) {
        for (U op:{0x9d,0x8b}) { gsmplayer::Message ignored(op);host.Deliver(ignored); }
        gsmplayer::Message done(t.Launch()?0x98:0x70);
        host.Deliver(done);
    }
    void Show(Trial t) {
        auto p=Call(0xad81d0,{0,0,0,0,0,manager});
        State(Field(12),Word(manager+0x29c),Word(p+16),Field(0xb4),
              host.Timed(timestamp),host.Identified(t.Host()),peer.Timed(timestamp),peer.Identified(t.Remote()),
              peer.Registered(0x85),Field(0x50)!=0);
    }
};
} // namespace gsmjoined
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    SetImport(0x10c5464,reinterpret_cast<void*>(gsmjoined::Ticks));
    HookJump(0xb02910,reinterpret_cast<void*>(gsmjoined::Validate));
    HookJump(0xb00380,reinterpret_cast<void*>(gsmjoined::JoinedProvider));
    HookJump(0xa9adb0,reinterpret_cast<void*>(gsmjoined::AddVoice));
    HookJump(0xb02a70,reinterpret_cast<void*>(gsmjoined::RemoveProvider));
    HookJump(0xa9af20,reinterpret_cast<void*>(gsmjoined::RemoveVoice));
    HookJump(0xb004e0,reinterpret_cast<void*>(gsmjoined::Launch));
    HookJump(0xad9bc0,reinterpret_cast<void*>(gsmjoined::Start));
    return gsmjoined::Run<gsmjoined::Original>(argc,argv);
}
