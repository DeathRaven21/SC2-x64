#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishsignals_fixture.h"

namespace skirmishsignals {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U __cdecl Valid() { Current();return 1; }
static void __cdecl Ended() { std::printf(" ended"); }
static void __fastcall Send(U value,const char** line) { Sent(value&255,*line); }
static void __stdcall SetLabel(U p,const Text* text,U a,U b) {
    Check(!a && !b);
    auto& font=*reinterpret_cast<Text*>(p+0x7c);
    stats32::Take(font);
    stats32::Init(font,text->c_str());
}
static void __fastcall Scroll(U p) { Bottom(reinterpret_cast<Text*>(p+0x7c)->c_str()); }

static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::registration=[](const char* name,U address) {
        constexpr U handlers[]{
            0xc7dec0,0xc7e660,0xc7e9e0,0xc7ea80,0xc7eaf0,0xc7f060,0xc7f120,0xc7f4e0,
            0xc7f590,0xc7fab0,0xc7fb60,0xc7ff40,0xc7fff0,0xc80080,0xc80180,0xc80360,
            0xc803e0,0xc80460,0xc805e0,0xc80670,0xc806f0,0xc80770,0xc807e0,0xc80850,
            0xc808d0,0xc80940
        };
        for (U i=0;i<sizeof handlers/sizeof *handlers;++i)
            if (address==handlers[i]) return mainmenu::Add(name,i);
        Check(false);
    };
    frontend32::focus=[](U p) { Check(!p);std::printf(" unfocus"); };
    frontend32::localize=Localize;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xad8420,reinterpret_cast<void*>(Send));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb1c280,reinterpret_cast<void*>(Scroll));
    HookJump(0xca7520,reinterpret_cast<void*>(Ended));
}
struct Original {
    U session=Call(0xad53c0);
    gsmplayer::Record player;
    frontend32::Scene scene;
    frontend32::Control chat;
    Text& Label() { return *reinterpret_cast<Text*>(chat.Address()+0x7c); }
    Original() {
        Check(Call(0xc6d930)==self);
        Word(0x18f60b4)=session;
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f60b0)=1;
        Byte(self+0x98)=1;
        Word(P(&player)+0x10)=42;
        Byte(P(&player)+0x2a)=trial.Disconnect();
        Call(0x405770,{0,P(&player)+0x40},{P(trial.Player()),U(std::strlen(trial.Player()))});
        if (trial.Hosting()) {
            gsmgame::Record game;
            Call(0xad54a0,{0,P(&game)},{session,P(&player)});
        }
        chat.Init("label_chat_area");
        stats32::Init(Label(),trial.Initial());
        scene.Reset(true,true);
        if (trial.Label()) scene.Add(chat);
        Word(self)=scene.Address();
    }
    ~Original() {
        stats32::Take(Label());
        Call(0xc6db60);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Actions(bool add) { Call(add?0xc70400:0xc705a0); }
    void Listen(bool add) { Call(add?0xc700e0:0xc70270); }
    void Submit() {
        Text line{};
        stats32::Init(line,trial.Message());
        Call(0xc7c3b0,{},{P(&line)});
        stats32::Take(line);
    }
    U Notify(int kind) {
        Byte(self+0x70)=Byte(self+0x71)=0;
        U copy[4]{};
        Check(Call(0xad5170,{0,session},{P(copy+1),U(kind)})==P(copy+1));
        U count=0;
        constexpr U listeners[]{0,0,0xc7dc40,0xc7dc30,0xc7dc60,0xc81640,0xc815d0,
            0xc7dd00,0xc7dd20,0xc7de20,0xc81560,0xc7dd10,0,0xca7520};
        for (U p=Word(copy[2]);p!=copy[2];p=Word(p)) {
            U callback=Word(p+8);
            Check(++count<=2 && callback==listeners[kind]);
            if (kind==8) {
                U size=U(std::strlen(trial.Message())+1);
                U line=Call(0xefe00e,{},{size});
                std::memcpy(reinterpret_cast<void*>(line),trial.Message(),size);
                Call(callback,{},{P(&player),1,line});
            } else Call(callback,{},{P(&player),0});
        }
        Check(count==copy[3]);
        Call(0xad5050,{P(copy)});
        return count;
    }
    void Dump() {
        Status(Byte(self+0x70),Byte(self+0x71),Byte(self+0x5c),Byte(self+0x5d),
               Byte(self+0x5e),Byte(0x18f60b0));
    }
};
} // namespace skirmishsignals
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishsignals::Prepare();
    return skirmishsignals::Run<skirmishsignals::Original>(argc,argv);
}
