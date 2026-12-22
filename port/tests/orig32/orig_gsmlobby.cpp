#include "gsm_adapter.h"
#include "../gsmlobby_fixture.h"

namespace gsmlobby {
using gsmadapter32::B;
using gsmadapter32::Field;
using gsmadapter32::Word;
using gsmadapter32::link;

U __stdcall Steam(U self) {
    std::printf(" S");
    Word(self)=3;
    // The readiness query at 0xb0b180 takes the recursive mutex at +8.
    // Initialize its depth, owner thread, wait state and event handle,
    // including the last two words when the allocator reuses a provider.
    Word(self+8)=Word(self+12)=Word(self+16)=Word(self+20)=0;
    B(self+0x359)=0;
    return self;
}
U __stdcall LAN(U self) { std::printf(" L"); return self; }
void __stdcall EndSteam(U self) {
    Check(!Word(self+8) && !Word(self+12) && !Word(self+16) && !Word(self+20));
    std::printf(" s");
}
void __stdcall EndLAN(U) { std::printf(" l"); }
void __cdecl Shutdown() { std::printf(" X"); }
U __fastcall Display(U out) {
    std::printf(" N");
    Word(out)=P(name.c_str());
    return out;
}

struct Original {
    Original() {
        Call(0x108eb70);
        Check(Field(0)==0x13a21bc && Field(4)==link+4 && Field(8)==link+4);
        Check(!Field(0xc) && !Field(0x10) && !Field(0x28) && Field(0x8c)==1);
        Check(Field(0x1c) && !Field(0x20));
        for (U off:{0x48u,0x54u,0x90u,0xacu,0xb8u,0xc4u}) {
            U head=Field(off+4);
            Check(head && !Field(off+8) && Word(head)==head && Word(head+4)==head);
            if (off!=0x90 && off!=0xac) Check(Word(head+8)==head);
        }
        Check(!Field(0x228) && !Field(0x22c) && !Field(0x230) && !Field(0x234));
        Check(Field(0x23c+0x10)==~0u);
    }
    void Show() {
        U steam=Call(0xae5420),lan=Call(0xae5570);
        Check(steam==Field(0x1c) && lan==Field(0x20));
        if (steam) B(steam+0x359)=profile;
        U out=0;
        Check(Call(0xae5650,{0,0,0,0,P(&out)})==P(&out) && out);
        State(steam,lan,reinterpret_cast<const char*>(out),steam && (Call(0xb0b180,{0,0,0,0,steam})&255));
        if (!steam || !profile) Call(0xefe003,{},{out});
    }
    void StartSteam() {
        U first=Call(0xae5380);
        Check(first && Call(0xae5380)==first);
    }
    void StartLAN() {
        U first=Call(0xae54d0);
        Check(first && Call(0xae54d0)==first);
    }
    void ReleaseSteam() { Check(!(Call(0xae5430,{0,0,0,0,0,link})&255)); }
    void ReleaseLAN() { Check(!(Call(0xae55b0,{0,0,0,0,0,link})&255)); }
    void Invite(U i) {
        U invite[0xb8/4]{};
        invite[4]=i;
        Check(Call(0xae5120,{0,0,0,0,P(invite)})==P(invite));
        Check(!invite[0] && !invite[1] && !invite[2] && !invite[3] && invite[4]==i);
        Check(invite[9]==~0u);
        gsmplayer::Transfer(P(invite+5),i,false);
        gsmplayer::Transfer(P(invite+5),i,true);
        Call(0xae5150,{P(invite)});
    }
    ~Original() {
        U steam=Field(0x1c),lan=Field(0x20);
        Call(0x10bedd0);
        // Shutdown precedes final destruction of the synthetic provider owners.
        if (lan) Call(0xae5630,{0,0,0,0,lan});
        if (steam) Call(0xae54b0,{0,0,0,0,steam});
    }
};
} // namespace gsmlobby

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    unsigned provider[0x670/4]{};
    for (unsigned state=0;state<=7;++state) {
        provider[0]=state;
        gsmlobby::Check((Call(0xb0b180,{0,0,0,0,P(provider)})&255)==(state==3));
    }
    HookJump(0xaff2c0,reinterpret_cast<void*>(gsmlobby::Steam));
    HookJump(0xaf6730,reinterpret_cast<void*>(gsmlobby::LAN));
    HookJump(0xaffac0,reinterpret_cast<void*>(gsmlobby::EndSteam));
    HookJump(0xaf6800,reinterpret_cast<void*>(gsmlobby::EndLAN));
    HookJump(0xb02c30,reinterpret_cast<void*>(gsmlobby::Shutdown));
    HookJump(0xb02e40,reinterpret_cast<void*>(gsmlobby::Display));
    return gsmlobby::Run<gsmlobby::Original>(argc,argv);
}
