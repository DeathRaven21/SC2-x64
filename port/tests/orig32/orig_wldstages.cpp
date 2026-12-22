#include "bvser.h"
#include "ref_view.h"
#include "../wldstages_fixture.h"

namespace wldstages {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U provider,driver,clients,device,pool,handle[5],state[12];
static bool hasClients;
static void __thiscall Prefetch(void*) { Log('P'); }
static bool __thiscall Maui(void*) { return MauiReady(); }
static void __thiscall Interface(void*,bool replay) { Log(replay?'R':'G'); }
static void __thiscall Scenes(void*) { Log('N'); }
static void __thiscall PostInit(void*) { Log('I'); }
static void __thiscall Waiting(void*) { Log('W'); }
static void __thiscall Dismiss(void*) { Log('D'); }
static void __thiscall Start(void*) { Check(Word(0x18ca630)==11);Log('S'); }
static U __cdecl List() { return 0x100; }
static void __stdcall Attach(U list) { Check(list==0x100 && !Word(0x18f069c));Log('A'); }
static void __cdecl SampleMemory() { Check(Word(0x18ca630)==9);Log('M'); }
static void __thiscall Poll(void*) { Log('p'); }
static void __thiscall Release(void*) { Log('r'); }
static U __thiscall Clients(void*) { return hasClients?P(&clients):0; }
static void __thiscall Ready(void*) { Log('Y'); }
static bool __thiscall Everyone(void*) { return EveryoneReady(); }
static bool __thiscall Timeouts(void*) { return Timeout(); }
static U __cdecl Device() { return P(&device); }
static U __thiscall Resources(void*) { return P(&pool); }
static U* __thiscall Texture(void*,U* out,const char* name) {
    Check(!std::strcmp(name,"scene.dds"));
    Log('T');
    out[0]=P(handle);
    out[1]=0;
    return out;
}
static void Prepare() {
    bvser32::Redirect();
    static U ui[14]{},sim[8]{},peers[29]{},ops[15]{},items[14]{};
    provider=P(ui);driver=P(sim);clients=P(peers);
    ui[4]=U(Waiting);ui[6]=U(Dismiss);ui[7]=U(Prefetch);ui[8]=U(Maui);
    ui[9]=U(Interface);ui[10]=U(Start);ui[12]=U(Scenes);ui[13]=U(PostInit);
    sim[3]=U(Clients);sim[5]=U(Poll);sim[7]=U(Release);
    peers[11]=U(Ready);peers[12]=U(Everyone);peers[28]=U(Timeouts);
    ops[14]=U(Resources);items[13]=U(Texture);
    device=P(ops);pool=P(items);
    handle[0]=P(state);state[8]=1;
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0xa68420,reinterpret_cast<void*>(List));
    HookJump(0xa68480,reinterpret_cast<void*>(Attach));
    HookJump(0xbbca20,reinterpret_cast<void*>(SampleMemory));
    HookJump(0xaf1160,reinterpret_cast<void*>(Show));
    HookJump(0xaf11d0,reinterpret_cast<void*>(Hide));
    Word(0x18f0698)=P(&driver);
}
struct Original {
    reftest::Text name;
    void Begin(bool replay,U phase) {
        hasClients=true;
        Check(!Word(0x18f069c) && !Byte(0x18ca5e7) && !Byte(0x18ca634));
        name.assign("scene.dds",9);
        Word(0x18f2578)=P(&name);
        Word(0x18f257c)=Word(0x18f2580)=P(&name)+28;
        auto p=Call(0xefe00e,{},{52});
        Word(0x18f069c)=Call(0xa73690,{p});
        Byte(p+0x25)=replay;
        Word(0x18ca630)=phase;
    }
    ~Original() {
        Check(!Word(0x18f069c) && !Byte(0x18ca5e6));
        std::free(reinterpret_cast<void*>(Word(0x18f25a0)));
        Word(0x18f25a0)=Word(0x18f25a4)=Word(0x18f25a8)=0;
        Word(0x18f2578)=Word(0x18f257c)=Word(0x18f2580)=0;
    }
    U Phase() const { return Word(0x18ca630); }
    U Pending() const { return !!Word(0x18f069c); }
    bool Advance(bool available,bool exit) {
        Word(0x18ca62c)=available?P(&provider):0;
        Byte(0x18ca5e6)=exit;
        state[11]=SheetsReady();
        U again=0;
        switch (Phase()) {
        case 5: Call(0xa81a40,{0,0,0,0,0,P(&again)});break;
        case 6: Call(0xa81b10,{P(&again)});break;
        case 7: Call(0xa81c50,{P(&again)});break;
        case 9: Call(0xa81d30,{},{P(&again)});break;
        case 10: Call(0xa81e80,{},{P(&again)});break;
        default: std::abort();
        }
        return again!=0;
    }
    void CheckTimeouts(bool present) {
        hasClients=present;
        Call(0xa81e30);
    }
};
} // namespace wldstages

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    wldstages::Prepare();
    return wldstages::Run<wldstages::Original>(argc,argv);
}
