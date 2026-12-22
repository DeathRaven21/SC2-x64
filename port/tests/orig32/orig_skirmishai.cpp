#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishai_fixture.h"

namespace skirmishai {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper,methods[8]{};
static U __cdecl Valid() { return 1; }
static U __cdecl Session() { return Word(0x18f60b4); }
static U __cdecl Lua() { return wrapper; }
static U __cdecl Read(const char* path,U* env) {
    bool colors=!std::strcmp(path,"/lua/common/GameColors.lua");
    Check(colors || !std::strcmp(path,"/lua/ui/lobby/aitypes.lua"));
    U object[5]{};
    blueprint32::Get(wrapper,object,colors?"palette":"lobby");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
static void Print(U p) {
    auto field=[&](U offset) { return reinterpret_cast<Text*>(p+offset)->c_str(); };
    Player(Word(p+0x10),int(Word(p+0x24)),Byte(p+0x28),Byte(p+0x29),Byte(p+0x35),
           int(Word(p+0x1c)),Byte(p+0x34),Byte(p+0x2a),field(0x40),field(0x78));
}
static U __cdecl Publish() { return 0; }
static U __stdcall Remove(U,U reason) { Check(reason==2);return 0; }
static void __fastcall Sound(U p,U,const Text* path) { Check(p==0x18f0c20);Cue(path->c_str()); }
static void __fastcall ShowCustom(U p,U,U show,int slot) {
    Check(p==0x18f5af8 && show);
    Custom(slot);
}
static U __fastcall Submit(U p,U,U player,U index) {
    Check(p==Session() && index==19);
    std::printf(" submit");
    Print(player);
    return 1;
}
static void __stdcall Mark(U p,U id) { Check(p==self && id==Word(self+0xbc));ShowStarts(id); }
extern "C" __attribute__((used)) void __cdecl OpenSkirmishSeat(int mode,U p,U added) {
    Popup(mode,added);
    Print(p);
}
static __attribute__((naked)) void PopupSeat() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %eax;call _OpenSkirmishSeat;addl $12,%esp;ret $8");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    methods[7]=P(reinterpret_cast<void*>(Sound));
    Word(0x18f0c20)=P(methods);
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xc4b130,reinterpret_cast<void*>(Session));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xa31570,reinterpret_cast<void*>(Random));
    HookJump(0xc33010,reinterpret_cast<void*>(ShowCustom));
    HookJump(0xc85fe0,reinterpret_cast<void*>(PopupSeat));
    HookJump(0xad65f0,reinterpret_cast<void*>(Submit));
    HookJump(0xc71400,reinterpret_cast<void*>(Mark));
    HookJump(0xaee4c0,reinterpret_cast<void*>(Publish));
    HookJump(0xaeb360,reinterpret_cast<void*>(Remove));
}
struct Original {
    script32::State vm;
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc6d930)==self);
        Call(0xc7a420,{},{self});
        gsmgame::Record game;
        U g=P(&game);
        Byte(g+0x80)=trial.Capacity();
        for (U j=0;j<trial.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=trial.Id(j);
            Byte(p+0x28)=Byte(p+0x35)=j;
            Word(p+0x1c)=Word(p+0x20)=j;
            Byte(p+0x2b)=trial.Observer(j);
            Byte(p+0x2a)=trial.Human(j);
            if (trial.Human(j)) ++Byte(g+0x25);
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
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f5b19)=trial.CustomVisible();
        Word(self+0xbc)=trial.Selected();
    }
    void Open(int seat) { Call(0xc76a20,{},{U(seat)}); }
    void Change(int seat,int value) { Call(0xc787d0,{},{self,U(seat),U(value)}); }
    void Dump() {
        const auto s=Session();
        State(Word(self+0xbc),Word(s+0x40),Byte(s+0x3d),Word(s+0x38));
        U head=Word(s+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) Print(it+16);
        Check(!vm.Top());
    }
    ~Original() {
        Call(0xc6db60);
        U session=Session();
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishai
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishai::Prepare();
    return skirmishai::Run<skirmishai::Original>(argc,argv);
}
