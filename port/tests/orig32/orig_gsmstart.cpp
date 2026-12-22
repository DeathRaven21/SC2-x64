#include "gsm_game.h"
#include "gsm_peers.h"
#include "../gsmstart_fixture.h"
#include <windows.h>

namespace gsmstart {
using bvser32::Word;
static U actor,instance;
static unsigned char& B(U at) { return *reinterpret_cast<unsigned char*>(at); }
static unsigned short& Port(U game) { return *reinterpret_cast<unsigned short*>(game+0x44); }
static bool __thiscall StartLAN(void*,U game,U flags) {
    BeginLAN(Port(game),flags);
    return false;
}
static bool __thiscall StartSteam(void*,U game) {
    BeginSteam(Port(game));
    return false;
}
static bool __stdcall ProviderLaunch(U) {
    Launch(Word(actor+0x29c),Word(0x18f206c));
    return false;
}
static U __cdecl UDP(U ref) {
    U port;
    asm volatile("movl %%edi,%0":"=r"(port));
    Check(!Word(ref) && !Word(ref+4));
    Create(2,port&65535);
    return instance;
}
static U __cdecl Steam() { Create(4,0);return instance; }
static U __cdecl TCP() { std::abort(); }

struct Original {
    Trial t;
    gsmpeers::Tree recipients;
    U probe[3]{0x134259c,0,0},control[3]{0,1,2};
    explicit Original(Trial input):t(input) {
        gsmgame::Record g;
        Port(P(&g))=t.Port();
        B(P(&g)+0xd1)=t.UseConnector();
        actor=Call(0xad5420,{},{P(&g),45});
        Check(actor);
        Word(0x18f2088)=t.Busy()?123:0;
        Word(0x18f206c)=0;
        Word(0x18f2070)=t.Mode();
        Word(0x18f2078)=t.ProviderBits()&1;
        Word(0x18f207c)=t.ProviderBits()&2;
        Word(0x18f2080)=t.ProviderBits()&4;
        Word(0x18f20ac)=P(&recipients.nil);
        instance=t.Connector()?P(probe):0;
        if (t.Connector()>=2) {
            probe[1]=instance;
            probe[2]=P(control);
            control[1]=t.Connector()==2;
        }
    }
    ~Original() {
        if (Word(0x18f2090)) {
            Check(Word(0x18f2090)==P(control) && control[2]==3);
            Call(0x4a6cc0,{0x18f208c});
        }
        Check(control[2]==2);
        Word(0x18f208c)=Word(0x18f2090)=0;
        Word(0x18f2088)=Word(0x18f20ac)=0;
        Word(0x18f2078)=Word(0x18f207c)=Word(0x18f2080)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    void Start() {
        U result=t.ThroughManager()?Call(0xad5610,{0,0,0,0,actor},{t.Flags()})
                                  :Call(0xaeab30,{0,actor+24},{t.Flags()});
        Display(result&255,Word(actor+0x29c),Word(0x18f206c),Word(0x18f2088)==actor,
                Word(0x18f2090) && Word(Word(0x18f2090)+4));
    }
};
} // namespace gsmstart
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    // Route every provider and transport factory to the local recorders.
    HookJump(0xaf7a50,reinterpret_cast<void*>(gsmstart::StartLAN));
    HookJump(0xb02820,reinterpret_cast<void*>(gsmstart::StartSteam));
    HookJump(0xb004e0,reinterpret_cast<void*>(gsmstart::ProviderLaunch));
    HookJump(0x4b24d0,reinterpret_cast<void*>(gsmstart::TCP));
    HookJump(0x4b92e0,reinterpret_cast<void*>(gsmstart::UDP));
    HookJump(0x4ae830,reinterpret_cast<void*>(gsmstart::Steam));
    return gsmstart::Run<gsmstart::Original>(argc,argv);
}
