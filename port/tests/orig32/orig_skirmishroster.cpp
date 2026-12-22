#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishroster_fixture.h"

namespace skirmishroster {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper;
static std::string labels[Count],textures[Count];
static U __cdecl Valid() { return 1; }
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
static void __stdcall Label(U p,const Text* text,U a,U b) {
    U id=Word(p+0x50);
    Check(id<Count && !a);
    if (id%Stride==Name) {
        U j=id/Stride, options=0;
        trial.Options(j,[&](const char*,const char*) { ++options; });
        Check(bool(b)==(!trial.Occupied(j) || trial.Human(j) || options));
    } else Check(!b);
    labels[id].assign(text->c_str(),text->size);
}
extern "C" __attribute__((used)) void __cdecl RosterImage(U p,const char* value) {
    U id=Word(p+0x50);
    Check(id<Count);
    textures[id]=value;
}
static __attribute__((naked)) void Texture() {
    asm volatile("pushl 4(%esp);pushl %edi;call _RosterImage;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb17f00,reinterpret_cast<void*>(Texture));
}
static void Assign(U p,const char* value) { Call(0x405770,{0,p},{P(value),U(std::strlen(value))}); }
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count];
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U g=P(&game);
        for (U j=0;j<4;++j) if (trial.Occupied(j)) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=j;
            Byte(p+0x35)=trial.Start(j);
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            Byte(p+0x29)=trial.Race(j);
            Byte(p+0x34)=trial.Any(j);
            Word(p+0x1c)=U(trial.Flag(j));
            Word(p+0x24)=U(trial.TeamId(j));
            Assign(p+0x40,trial.Player(j).c_str());
            Assign(p+0x78,trial.Difficulty(j));
            auto& options=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
            trial.Options(j,[&](const char* key,const char* value) {
                sti32::strings::Insert(options,{key,value},true);
            });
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
        Byte(0x18ca540)=1;
        Word(self+0x34)=trial.Row();
        Byte(self+0x50)=trial.Multiplayer();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(NameOf(j).c_str());
            e.Flag(0x78)=trial.Visible(j);
            Word(e.Address()+0x50)=j;
            Word(e.Address()+0xe8)=0x778899ff;
            labels[j]="old";
            textures[j].clear();
            scene.Add(e);
        }
    }
    ~Original() {
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Display() {
        Call(0xc71850,{},{self});
        U visible[2]{};
        for (U j=0;j<Count;++j) {
            if (items[j].Flag(0x78)) visible[j/32]|=1u<<(j%32);
            Item(j,labels[j],textures[j],Word(items[j].Address()+0xe8));
        }
        std::printf(" |%x/%x",visible[0],visible[1]);
    }
};
} // namespace skirmishroster
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishroster::Prepare();
    script32::State vm;
    skirmishroster::wrapper=P(vm.wrapper);
    skirmishroster::Check(!vm.Run(skirmishroster::script));
    int result=skirmishroster::Run<skirmishroster::Original>(argc,argv);
    skirmishroster::Check(!vm.Top());
    return result;
}
