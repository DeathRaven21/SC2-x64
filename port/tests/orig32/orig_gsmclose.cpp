#include "gsm_pending.h"
#include "client32.h"
#include "../gsmclose_fixture.h"

namespace gsmclose {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using bvser32::Word;

static U* refs;
static U waits,nested;
static void __cdecl Steam() { Closed(1,B(link+0x224),Field(12),Field(0x28)!=0); }
static void __thiscall LAN(void*) { Closed(2,B(link+0x224),Field(12),Field(0x28)!=0); }
static void __thiscall Dispose(void*) { Check(refs[1]==0); }
static void __thiscall Release(void*) {
    Check(refs[1]==2);
    std::printf(" release");
}
static void __thiscall Poll(void*) {
    Check(refs[1]==2);
    std::printf(" poll");
    if (!waits) --refs[1];
}
static void __stdcall Wait(U ms) {
    // SessionExit::Apply holds its own outer lock across Close(true).
    Check(ms==25 && waits && refs[1]==1 && Field(0x64)==nested);
    std::printf(" wait%u",ms);
    if (!--waits) --refs[1];
}

struct Original {
    gsmadapter32::Adapter adapter;
    gsmadapter32::Peer peer;
    U manager=Call(0xad53c0),provider=Field(0x1c);
    U ops[14]{},connector=P(ops);
    U destroy[3]{0,P((void*)Dispose),0},control[3]{P(destroy),1,3};
    explicit Original(Trial t) {
        Check(manager!=0);
        refs=control;
        waits=t.Waits();
        nested=t.i%6>=4;
        ops[1]=P((void*)Release);
        ops[13]=P((void*)Poll);
        Field(0x10)=2;
        Field(12)=1;
        Field(0x1c)=t.Steam()?provider:0;
        Field(0x20)=t.Lan()?1:0;
        Field(0x28)=t.Attached()?manager:0;
        Field(0x2c)=t.Connector()?P(&connector):0;
        Field(0x30)=t.Connector()?P(control):0;
        if (t.Connector()==1) control[1]=0;
        if (t.Pending()) peer.Pending(213,25,true);
        if (t.Mapped()) gsmadapter32::Adapter::SetPeer(7,P(&peer));
        Word(0x18ca630)=t.Phase();
        B(0x18ca5e6)=0;
        Call(0xaf03d0,{},{P((void*)Notice)});
    }
    ~Original() {
        Check(!Field(0x28) && !Field(0x50) && !Field(0xb4));
        Field(0x1c)=provider;
        Field(0x20)=Field(0x2c)=Field(0x30)=Field(0x34)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Close(bool now) { Call(0xaea910,{0,0,0,0,link},{U(now)}); }
    void Reset() { Call(0xaea9c0,{0,0,0,0,0,link}); }
    void Detach() { std::printf(" detach%u",Call(0xaeaa70,{},{manager})&255); }
    void Exit(U reason,bool now) { Call(0xaf0080,{0,link},{reason,U(now)}); }
    void Apply() { Call(0xaf0120,{0,link}); }
    void Drain() {
        // Exercise the queued branch only. An idle update with a live
        // connector would also run the unrelated accept/dispatch loop.
        if (!B(link+0x224)) return;
        // The original update polls the idle platform even for a LAN host.
        U before=Field(0x1c),idle[0x360/4]{};
        Field(0x1c)=P(idle);
        Call(0xaef0f0,{},{0});
        Field(0x1c)=before;
    }
    void Show() {
        State(Field(12),B(link+0x224),Field(0x28)!=0,Field(0x50),Field(0xb4),
              peer.Timed(213),peer.Identified(25),Field(0x30) && control[1],
              Word(manager+0x29c),Word(0x18ca630),B(0x18ca5e6),Call(0xaf0250)&65535);
    }
};
} // namespace gsmclose

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    gsmadapter32::Prepare();
    HookJump(0xb02c30,reinterpret_cast<void*>(gsmclose::Steam));
    HookJump(0xaf7990,reinterpret_cast<void*>(gsmclose::LAN));
    SetImport(0x10c54b0,reinterpret_cast<void*>(gsmclose::Wait));
    return gsmclose::Run<gsmclose::Original>(argc,argv);
}
