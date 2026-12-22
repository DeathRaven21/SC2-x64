#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishsettings_fixture.h"

namespace skirmishsettings {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper;
static U __cdecl Valid() { return 1; }
static U __cdecl Lua() { return wrapper; }
static U __cdecl NoPrefs() { return 0; }
static void __fastcall Send(U value,const char** line) { Message(value&255,*line); }
static void __stdcall SetLabel(U p,const Text* text,U a,U b) {
    Check(!a && !b);
    auto& value=*reinterpret_cast<Text*>(p+0x7c);
    stats32::Take(value);
    stats32::Init(value,text->c_str());
}
static void __fastcall Scroll(U p) { Chat(reinterpret_cast<Text*>(p+0x7c)->c_str()); }
static U __fastcall Submit(U session,U,U g,U id) {
    Check(session==Word(0x18f60b4));
    U ready=0,end=Word(g+0x1c);
    for (U it=Word(end);it!=end;Call(0xa7c7d0,{0,0,P(&it)}))
        if (Byte(it+0x3d)) ready|=1u<<Byte(it+0xc);
    auto field=[&](U offset) { return reinterpret_cast<Text*>(g+offset)->c_str(); };
    Game(id,ready,field(0xa0),int(Word(g+0xfc)),field(0xe0),field(0x138),field(0x100),
         int(Word(g+0xd8)),Byte(g+0xdc),Byte(g+0xd0),Byte(g+0x154),field(0x11c),Byte(g+0x1b7));
    return 1;
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0xaca9b0,reinterpret_cast<void*>(NoPrefs));
    HookJump(0xad8420,reinterpret_cast<void*>(Send));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb1c280,reinterpret_cast<void*>(Scroll));
    HookJump(0xad6760,reinterpret_cast<void*>(Submit));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control chat,context,mic[8];
    gsmgame::Record game;
    Text& Label() { return *reinterpret_cast<Text*>(chat.Address()+0x7c); }
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(!vm.Run(("build("+std::to_string(trial.i)+")").c_str()));
        Check(Call(0xc6d930)==self);
        U g=P(&game);
        Word(g+0xd8)=trial.Speed();
        Byte(g+0xdc)=trial.Adjustable();
        Byte(g+0x1b7)=!trial.DLC();
        for (U j=0;j<4;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=j;
            Byte(p+0x2d)=trial.Ready(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{g,19});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=19;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,g,P(&me)});
        }
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Byte(self+0x50)=trial.Multi();
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f60e3)=trial.DLC();
        for (U j=0;j<8;++j) {
            mic[j].Init(("p"+std::to_string(j+1)+"_micon").c_str());
            scene.Add(mic[j]);
        }
        context.Init("g_context_y");
        scene.Add(context);
        chat.Init("label_chat_area");
        stats32::Init(Label(),trial.Existing()?"Previous":"");
        if (trial.Label()) scene.Add(chat);
        Call(0xc6dd80,{},{self});
        U bit=1;
        for (U p=Word(self+0x28);p!=Word(self+0x2c);p+=0xa8,bit<<=1)
            if (!(trial.Active()&bit)) Call(0x405770,{0,p+0x44},{P("skip"),4});
    }
    ~Original() {
        stats32::Take(Label());
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Apply() {
        Call(0xc77430,{},{self,P(&game),trial.Initial()});
        Submit(Word(0x18f60b4),0,P(&game),0);
        Check(!vm.Top());
    }
};
} // namespace skirmishsettings
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishsettings::Prepare();
    return skirmishsettings::Run<skirmishsettings::Original>(argc,argv);
}
