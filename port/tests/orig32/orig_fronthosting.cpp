#include "frontend_preferences.h"
#include "frontend_scene.h"
#include "../fronthosting_fixture.h"
#include <windows.h>

namespace fronthosting {
using frontend32::Word;
using frontend32::Byte;
constexpr U slot=0x18f60b4,attached=0x18f2088,mode=0x18f2070;
static U ids[3]{},names[8]{},account=P(ids),friends=P(names);
static U methods[3]{},actor=P(methods),setup[12]{};
static U startTicks,listener,selected;
static U __cdecl Account() { return Identity()?P(&account):0; }
static U __cdecl Friends() { return P(&friends); }
static U __thiscall GetID(U self,U* id) {
    Check(self==P(&account));
    id[0]=U(User());
    id[1]=U(User()>>32);
    return P(id);
}
static const char* __thiscall GetName(U self,U low,U high) {
    Check(self==P(&friends));
    return Display((ID(high)<<32)|low);
}
static U __cdecl StartTicks() { startTicks=Start();return P(&startTicks); }
static U __cdecl Create() { Created();listener=0;return P(&actor); }
static U __thiscall Attach(U self,U event,U fn) {
    Check(self==P(&actor) && self==Word(slot) && event==0 && fn==0xc4c4a0 && !listener);
    listener=fn;
    return 1;
}
static U __thiscall Release(U self,U flag) {
    Check(flag==1 && self==Word(slot) && self==P(&actor));
    Word(attached)=0;
    return self;
}
static const char* String(U address) { return reinterpret_cast<const stats32::Text*>(address)->c_str(); }
static U __thiscall Begin(U game,U manager,U player) {
    Check(manager==P(&actor) && manager==Word(slot) && listener==0xc4c4a0);
    Check(!Byte(game+0xdc) && !Word(game+0x40) && !Word(game+0x20));
    Word(attached)=manager;
    Data(String(game+0x48),String(game+0x64),String(game+0x84),
         String(game+0x180),String(game+0x160),Byte(game+0x24),Word(game+0x44)&65535,
         Word(game+0xbc),Byte(game+0xd1),int(Word(game+0xd4)),Byte(game+0x17c),
         Byte(game+0x19c),Byte(game+0x1a5),Byte(game+0xdd),Word(game+0x1a0));
    Player(String(player+0x40),ID(Word(player))|(ID(Word(player+4))<<32),Word(player+0x10),
           Byte(player+0x2a),Byte(player+0x2b),*reinterpret_cast<float*>(player+12));
    return !Reject();
}
static U __thiscall TrimPlayers(U self) { Check(self==Word(slot));Trim();return 1; }
static void SetFocus(U node) { Check(node==0x18f6020);Focus(); }
static U __cdecl Setup() { return P(setup); }
static U __stdcall Last(U p) {
    Check(p==P(setup));
    setup[11]=HasScenario()?selected:0;
    return HasScenario();
}
static U Owned(const char* value) {
    U bytes=0;
    Call(0xb92960,{0,0,0,0,0,P(&bytes)},{P(value)});
    Check(bytes!=0);
    return bytes;
}
struct Original : frontend32::Preferences {
    U provider[0x658/4]{},profile[8]{},stats[0x138c/4]{};
    U args[0x5c/4]{};
    stats32::Text map[3]{};
    Original() {
        Word(0x18f206c)=0;
        Word(mode)=InitialMode();
        Word(0x18f207c)=P(provider);
        Word(0x18f2084)=P(reinterpret_cast<void*>(&Create));
        Byte(P(provider)+0x359)=Platform();
        provider[0x654/4]=Profile()?P(profile):0;
        profile[4]=P(stats);
        Byte(P(profile)+0x18)=Ready();
        stats[0x1388/4]=Bits(Value(0));
        stats[0xb1c/4]=Bits(Value(1));
        Word(slot)=Word(attached)=Existing()?P(&actor):0;
        Byte(0x18f60b0)=0;
        Byte(0x18ca540)=Controller();
        selected=P(map);
        stats32::Init(map[0],MapID());
        stats32::Init(map[2],Scenario());
        Check(Call(0xc49da0,{},{P(args)})==P(args));
        auto set=[this](U off,const std::string& text) {
            Call(0x405770,{0,P(args)+off},{P(text.data()),U(text.size())});
        };
        set(0,Name());
        set(28,Description());
        set(56,Detail());
        for (U i=0;i<4;++i) Byte(P(args)+84+i)=Flag(i);
        Word(P(args)+88)=Input();
    }
    ~Original() {
        Call(0xc4b3f0,{},{P(args)});
        stats32::Take(map[0]);
        stats32::Take(map[2]);
        Word(slot)=Word(attached)=Word(0x18f207c)=0;
    }
    void Run() {
        U ok;
        switch (Operation()) {
            case 0:ok=Call(0xc4bc40,{0,P(args)},{Multiplayer(),Owned(MapID()),Owned(Scenario())});break;
            case 1:ok=Call(0xc4b1c0,{},{Multiplayer(),P(args),Owned(MapID()),Owned(Scenario())});break;
            case 2:ok=Call(0xc4b2e0,{},{Owned(MapID()),Owned(Scenario())});break;
            case 3:ok=Call(0xc4b4a0,{},{Owned(MapID()),Owned(Scenario())});break;
            case 4:ok=Call(0xc4bac0,{},{Owned(MapID()),Owned(Scenario())});break;
            default:ok=Call(0xc4bff0,{},{P(args),Mode()});break;
        }
        Inspect(ok&255,Word(slot),Word(attached),Byte(0x18f60b0),Word(mode),
                *reinterpret_cast<float*>(stats+0x1388/4),*reinterpret_cast<float*>(stats+0xb1c/4));
    }
};
static void Redirect() {
    frontend32::focus=SetFocus;
    ids[2]=P(reinterpret_cast<void*>(&GetID));
    names[7]=P(reinterpret_cast<void*>(&GetName));
    methods[2]=P(reinterpret_cast<void*>(&Release));
    Word(0x10c5b30)=P(reinterpret_cast<void*>(&Account));
    Word(0x10c5b20)=P(reinterpret_cast<void*>(&Friends));
    HookJump(0xad4eb0,reinterpret_cast<void*>(Attach));
    HookJump(0xad56d0,reinterpret_cast<void*>(Begin));
    HookJump(0xad6280,reinterpret_cast<void*>(TrimPlayers));
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xb81660,reinterpret_cast<void*>(StartTicks));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xaff250,reinterpret_cast<void*>(Setup));
    HookJump(0xac1a50,reinterpret_cast<void*>(Last));
}
} // namespace fronthosting
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    fronthosting::Redirect();
    return fronthosting::Run<fronthosting::Original>(argc,argv);
}
