#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishchoices_fixture.h"

namespace skirmishchoices {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper;
static U __cdecl Valid() { return 1; }
static U __cdecl Lua() { return wrapper; }
static U __cdecl Read(const char* path,U* env) {
    Check(!std::strcmp(path,"/lua/ui/lobby/aitypes.lua"));
    U object[5]{};
    blueprint32::Get(wrapper,object,"lobby");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
static U __fastcall Submit(U session,U,U p,U index) {
    Check(session==Word(0x18f60b4) && index==19);
    auto text=[&](U offset) { return reinterpret_cast<Text*>(p+offset)->c_str(); };
    Player(Word(p+0x10),int(Word(p+0x24)),int(Word(p+0x1c)),int(Word(p+0x20)),
           Byte(p+0x29),Byte(p+0x34),text(0x40),text(0x78));
    return 1;
}
static void __stdcall Mark(U p,U id) { Check(p==self && id==Word(self+0xbc));Show(id); }
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xa31570,reinterpret_cast<void*>(Random));
    HookJump(0xad65f0,reinterpret_cast<void*>(Submit));
    HookJump(0xc71400,reinterpret_cast<void*>(Mark));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[5];
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc6d930)==self);
        Call(0xc7a420,{},{self});
        gsmgame::Record game;
        U g=P(&game);
        Byte(g+0x80)=0;
        for (U j=0;j<3;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=j;
            Word(p+0x1c)=j;
            Word(p+0x20)=6-j;
            Word(p+0x24)=j+2;
            Byte(p+0x29)=trial.Race(j);
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            Byte(p+0x34)=trial.Any(j);
            stats32::Init(*reinterpret_cast<Text*>(p+0x40),"Older name");
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Word(0x18f60b4)=Call(0xad5420,{},{g,19});
        scene.Reset(true,true);
        Word(self)=scene.Address();
        for (U j=0;j<5;++j) {
            items[j].Init(names[j]);
            Word(items[j].Address()+0x50)=trial.Seat()+1;
            items[j].Flag(0x78)=1;
            if (trial.Has(j)) scene.Add(items[j]);
        }
        Word(items[4].Address()+0xd0)=U(trial.Selected());
    }
    ~Original() {
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Choose() {
        constexpr U handlers[]{0xc7f060,0xc7f4e0,0xc7fab0,0xc7ff40};
        U event[18]{};
        event[6]=U(trial.Key());
        bool result=frontend32::Dispatch(handlers[trial.Choice()],items[4],event,trial.Argument());
        U visible=0;
        for (U j=0;j<5;++j) if (items[j].Flag(0x78)) visible|=1u<<j;
        State(result,visible);
        Check(!vm.Top());
    }
};
} // namespace skirmishchoices
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishchoices::Prepare();
    return skirmishchoices::Run<skirmishchoices::Original>(argc,argv);
}
