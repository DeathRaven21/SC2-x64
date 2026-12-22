#include "gsm_game.h"
#include "gsm_message.h"
#include "gsm_peers.h"
#include "../gsmreceive_fixture.h"
#include <windows.h>

namespace gsmreceive {
using bvser32::Word;
constexpr U link=0x18f2060;
static Byte& B(U address) { return *reinterpret_cast<Byte*>(address); }
static U current;
static void __cdecl Log(const char*,...) {}
static void __cdecl Changed() { std::printf(" changed"); }
static void __cdecl State6() { std::printf(" state6"); }
static void __cdecl Notice(U reason) { std::printf(" reason%u",reason); }
static void __cdecl Removed(U player,U reason) { std::printf(" removed%u.%u",Word(player+16),reason); }
static void __cdecl ChatEvent(U player,U channel,U text) {
    Chat(Word(player+16),channel&255,reinterpret_cast<const char*>(text));
    if (text) Call(0xefe003,{},{text});
}
static U __cdecl Publish() { std::printf(" publish");return 0; }
static U __stdcall Remove(U player,U reason) { std::printf(" remove%u.%u",Word(player+16),reason);return 0; }
static void __thiscall Send(void*,U msg) {
    Sent(reinterpret_cast<const char*>(Word(msg)),Word(msg+4)-Word(msg));
}
static bool __stdcall Provider(U p) { Check(p==1);std::printf(" provider");return true; }
static bool __thiscall Start(void* manager) {
    Check(P(manager)==current);
    std::printf(" start%u",Word(link+12));
    return true;
}
static void Player(U data,Trial t,U slot,bool changed) {
    Word(data+16)=23+slot;
    Word(data+36)=changed?7:slot+1;
    B(data+40)=Byte(slot);
    B(data+42)=!slot || t.Human();
}
static void Game(U game,Trial t,bool changed) {
    Word(game+20)=t.Option(changed);
    Word(game+0x40)=23;
    B(game+0x25)=t.Human()?2:1;
    for (U slot=0;slot<2;++slot) {
        gsmgame::PlayerPair pair{slot,{}};
        Player(P(&pair.data),t,slot,changed);
        U result[2]{};
        Check(Call(0xadd560,{game+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
    }
}
struct Original {
    gsmpeers::Tree links{true},recipients;
    U vtable[5]{},peer[2]{};
    explicit Original(Trial t) {
        gsmgame::Record g;
        Game(P(&g),t,false);
        current=Call(0xad5420,{},{P(&g),23});
        Check(current);
        auto add=[](U kind,auto callback) {
            Check(Call(0xad4eb0,{0,current},{kind,P(reinterpret_cast<void*>(callback))})&255);
        };
        add(4,Removed);
        add(6,State6);
        add(7,Changed);
        add(8,ChatEvent);
        add(11,Notice);
        vtable[4]=P(reinterpret_cast<void*>(Send));
        peer[0]=P(vtable);
        Word(link+0x28)=t.Attached()?current:0;
        Word(link+0x58)=P(&links.nil);
        Word(link+0x4c)=P(&recipients.nil);
        Word(link+0xc)=t.Hosting();
        Word(link+0x10)=t.Mode();
        Word(link+0x1c)=t.Provider();
    }
    ~Original() {
        for (U offset:{0xc,0x10,0x1c,0x28,0x4c,0x58}) Word(link+offset)=0;
        Call(bvser32::Slot(current,2),{0,current},{1});
    }
    void Process(Trial t) {
        gsmplayer::Message message(t.Type());
        {
            gsmplayer::MessageStream stream(message,false);
            if (t.Player()) {
                gsmplayer::Record player;
                Player(P(&player),t,t.Slot(),true);
                stream.Write(P(&player));
            }
            if (t.Type()==0x93 || t.Type()==0x8c) {
                gsmgame::Record game;
                Game(P(&game),t,true);
                Call(0xaecd50,{P(&game)},{link,P(&stream)});
            }
            t.Tail([&](Byte b){Call(0xb83460,{0,P(&stream)},{b});});
        }
        Call(0xaea440,{0,link},{P(&message),P(peer)+4});
        std::printf(" result%u.%u",Word(link+12),Word(current+0x2c));
        U head=Word(current+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) {
            U p=it+16;
            Slot(Word(p+16),Word(p+36),B(p+45),B(p+46));
        }
    }
};
} // namespace gsmreceive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmreceive::Log));
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmreceive::Publish));
    HookJump(0xaeb360,reinterpret_cast<void*>(gsmreceive::Remove));
    HookJump(0xad9bc0,reinterpret_cast<void*>(gsmreceive::Start));
    HookJump(0xb004e0,reinterpret_cast<void*>(gsmreceive::Provider));
    return gsmreceive::Run<gsmreceive::Original>(argc,argv);
}
