#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishinput_fixture.h"

namespace skirmishinput {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U __cdecl Valid() { return 1; }
static void __fastcall Open(U p,U,U show) { Check(p==0x18f6de8 && show);ShowExclusions(); }
static void __fastcall MainMenu(U p,U,U show) { Check(p==0x18f6ae8);Main(show); }
static void __fastcall CancelSession(U p) { Check(p==Word(0x18f60b4));Leave(); }
static void __fastcall ChatMessage(U value,const char** line) { Sent(value&255,*line); }
static void __fastcall Clear(U p) {
    auto& text=*reinterpret_cast<Text*>(p+0x80);
    stats32::Take(text);
    stats32::Init(text,"");
    Cleared();
}
static void __stdcall Prompt(const char* msg,const char* ok,U yes,const char* cancel,U no,
                             U third,U other,U tutorial,U waiting,U pause) {
    Check(yes==0xc7de70 && !no && !third && !other && !tutorial && !waiting);
    Dialog(msg,ok,cancel,pause);
    if (trial.i&256) Call(yes);
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Loc;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xc6a390,reinterpret_cast<void*>(Open));
    HookJump(0xc59130,reinterpret_cast<void*>(MainMenu));
    HookJump(0xad6280,reinterpret_cast<void*>(CancelSession));
    HookJump(0xc7c6f0,reinterpret_cast<void*>(Start));
    HookJump(0xad8420,reinterpret_cast<void*>(ChatMessage));
    HookJump(0xb15bd0,reinterpret_cast<void*>(Clear));
    HookJump(0xc88080,reinterpret_cast<void*>(Prompt));
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count];
    Text& Input() { return *reinterpret_cast<Text*>(items[Edit].Address()+0x80); }
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        for (U j=0;j<8;++j) if (trial.Seat(j)) {
            gsmgame::PlayerPair pair{j,{}};
            Word(P(&pair.data)+0x10)=50+j;
            Byte(P(&pair.data)+0x28)=j;
            Byte(P(&pair.data)+0x2b)=trial.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Word(0x18f60b4)=Call(0xad5420,{},{P(&game),50});
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Byte(self+0x50)=trial.Multiplayer();
        Byte(self+0x98)=1;
        Word(self+0xc0)=0;
        for (int j=0;j<Count;++j) {
            items[j].Init(Name(j).c_str());
            if (trial.Has(j)) scene.Add(items[j]);
        }
        stats32::Init(Input(),trial.Text());
        Word(items[MapList].Address()+0xd0)=~0u;
    }
    ~Original() {
        stats32::Take(Input());
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Act(Action action,int key,int source=Source) {
        constexpr U handlers[]{0xc7e9e0,0xc7ea80,0xc7fff0,0xc80080,0xc80180,0xc80360,0xc803e0};
        for (int j=0;j<Count;++j) items[j].Flag(0x78)=trial.Visible(j);
        Byte(self+0x9a)=action==Chat && trial.Active();
        U event[18]{U(trial.Type())};
        event[6]=U(key);
        bool result=frontend32::Dispatch(handlers[action],items[source],event,trial.Argument());
        Mask mask{};
        for (int j=0;j<Count;++j) if (items[j].Flag(0x78)) mask[j/32]|=1u<<(j%32);
        U last=Word(self+0xc0);
        Status(result,last==items[Source].Address()?1:last==items[Other].Address()?2:0,mask,Input().c_str());
    }
};
} // namespace skirmishinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishinput::Prepare();
    return skirmishinput::Run<skirmishinput::Original>(argc,argv);
}
