#include "frontend_scene.h"
#include "script_state.h"
#include "gsm_game.h"
#include "../skirmishcontrol_fixture.h"

namespace skirmishcontrol {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper;
static char textures[Count];
static std::string queue,label;
static U __cdecl Valid() { return 1; }
static U __cdecl Lua() { return wrapper; }
static void __stdcall TextLabel(U p,const Text* value,U a,U b) {
    Check(!a && !b && Word(p+0x50)==Label);
    label.assign(value->c_str(),value->size);
}
extern "C" __attribute__((used)) void __cdecl ControllerRing(U p,const char* path) {
    auto j=Word(p+0x50);
    Check(j>=Seat && j<Context);
    textures[j]=Texture(path);
    queue+=textures[j];
}
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ControllerRing;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Loc;
    frontend32::refresh=[](U p) { Refresh(reinterpret_cast<Text*>(p+0x58)->c_str(),Word(p+0x98)); };
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetImage));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(TextLabel));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[Count];
    U child;
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc6d930)==self);
        scene.Reset(true,true);
        gsmgame::Record game;
        U g=P(&game);
        for (U j=0;j<4;++j) if (trial.PlayerAt(j)) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=33+j;
            Byte(p+0x28)=j;
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x35)=trial.Position(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{g,33});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=33;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,g,P(&me)});
        }
        Byte(0x18ca540)=1;
        Word(self)=scene.Address();
        Byte(self+0x50)=trial.Multiplayer();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(Name(j).c_str());
            Word(e.Address()+0x50)=j;
            e.Flag(0x95)=trial.Checked(j);
            e.Flag(0x78)=trial.Visible(j);
            Word(e.Address()+0x98)=trial.State(j);
            if (trial.Has(j)) scene.Add(e);
            textures[j]='-';
        }
        child=items[Label].Address();
        Word(items[Context].Address()+0x28)=P(&child);
        Word(items[Context].Address()+0x2c)=P(&child+1);
        label.clear();
    }
    void Setting(U index) {
        constexpr U fn[]{0xc75b20,0xc75b80,0xc75be0,0xc75c40};
        if (index==3) Call(fn[index],{0,self});
        else Call(fn[index],{0,0,0,0,self});
    }
    void Select(U row) { Call(0xc75d40,{},{self,row}); }
    void Clear() { Call(0xc759c0,{},{self}); }
    void DumpState() {
        U focus=Count,visible=0;
        for (U j=0;j<Count;++j) {
            if (Word(self+0x38)==items[j].Address()) focus=j;
            if (items[j].Flag(0x78)) visible|=1u<<j;
            Check(items[j].Flag(0x95)==trial.Checked(j));
        }
        Dump(Word(self+0x34),focus,visible,label);
        for (U j=0;j<Group;++j) std::printf("%u",Word(items[j].Address()+0x98));
        std::printf(" ");
        for (U j=Seat;j<Context;++j) std::putchar(textures[j]);
        std::printf(" %s",queue.c_str());
        queue.clear();
        Check(!vm.Top());
    }
    ~Original() {
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishcontrol
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishcontrol::Prepare();
    return skirmishcontrol::Run<skirmishcontrol::Original>(argc,argv);
}
