#include "gsm_adapter.h"
#include "client32.h"
#include "../gsminvite_fixture.h"

namespace gsminvite {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using bvser32::Word;
static Trial input;
static U instance;
static U __cdecl Connector() { std::printf(" create");return instance; }
static Id* __thiscall UserId(void*,Id* result) { *result=input.User();return result; }
static U __cdecl User() {
    static U methods[3]{0,0,P((void*)UserId)},service=P(methods);
    return input.User()?P(&service):0;
}
static U __thiscall Name(U* out) {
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
static void __cdecl OnGame(U game) { Game(Word(game+0xbc)); }
static void __cdecl Closed() {}
struct Original {
    gsmadapter32::Adapter adapter;
    U manager=0,originalProvider=Field(0x1c);
    U provider[0x670/4]{};
    U control[3]{0,1,2},probe[3]{0x134259c,0,0};
    explicit Original(Trial t) {
        input=t;
        Field(0x1c)=P(provider);
        if (t.Live()) {
            probe[1]=P(probe);
            probe[2]=P(control);
        }
        instance=P(probe);
        gsmgame::Record g;
        B(P(&g)+0xdd)=t.Campaign();
        B(P(&g)+0xd1)=t.Ranked();
        Word(P(&g)+0xbc)=t.Seed();
        manager=Call(0xad5420,{},{P(&g),0});
        Check(manager);
        Field(0x28)=t.Manager()?manager:0;
        Field(12)=t.Phase();
        Field(0x34)=P((void*)Exit);
        Field(0x38)=t.Notify()?P((void*)OnGame):0;
        Field(0x3c)=t.Notify()?P((void*)Started):0;
        B(0x18f2340)=t.Flag();
        B(0x18f60e3)=t.Voice();
        Word(0x18ca630)=0;
        B(0x18ca5e6)=0;
    }
    ~Original() {
        Field(0x28)=Field(0x34)=Field(0x38)=Field(0x3c)=0;
        if (Field(0x30)) Call(0x4a6cc0,{link+0x2c});
        Field(0x2c)=Field(0x30)=0;
        Check(control[1]==1 && control[2]==2);
        Field(0x1c)=originalProvider;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Queue(Trial t,U j) {
        gsmplayer::Record player;
        auto name=t.Name();
        Word(P(&player)+16)=45+j;
        Call(0x405770,{0,P(&player)+64},{P(name.c_str()),U(name.size())});
        B(P(provider)+0x359)=t.Platform();
        Id a=t.Inviter(j),b=t.Session(j);
        Call(0xaef090,{},{P(&player),t.Type(j),U(b),U(b>>32),U(a),U(a>>32)});
        // Only the mode selection sees platform availability. The script
        // supplies all identity and invitation calls, with callbacks offline.
        B(P(provider)+0x359)=0;
        Check(Field(0x23c+16)==45+j && gsmgame::Text(link+0x23c+64)==name);
    }
    void Request() { Call(0xaf0de0,{0,0,0,0,link}); }
    void Loss(bool direct) {
        if (direct) Call(0xaf0ef0);
        else B(link+0xa4)=1;
    }
    void Step() { Call(0xaef0f0,{},{0}); }
    void Show() {
        State(Field(12),Field(16),B(link+0xa5),Field(0x30) && control[1],
              B(link+0x225),Call(0xaf0250)&65535,Field(0x28)!=0,Word(manager+0x29c));
        U p=link+0x174;
        Player(Word(p)|(Id(Word(p+4))<<32),Word(p+16),B(p+42),B(p+43),B(p+8),B(p+60),clients::String(p+64));
    }
};
} // namespace gsminvite

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    gsmadapter32::Prepare();
    SetImport(0x10c5b30,reinterpret_cast<void*>(gsminvite::User));
    HookJump(0x4ae830,reinterpret_cast<void*>(gsminvite::Connector));
    HookJump(0xb02e40,reinterpret_cast<void*>(gsminvite::Name));
    HookJump(0xb02c30,reinterpret_cast<void*>(gsminvite::Closed));
    HookJump(0xaffd30,reinterpret_cast<void*>(gsminvite::Accept));
    return gsminvite::Run<gsminvite::Original>(argc,argv);
}
