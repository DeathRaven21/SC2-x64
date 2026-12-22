#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishedit_fixture.h"

namespace skirmishedit {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7108,player=self+8;
static U wrapper;
static U __cdecl Valid() { return 1; }
static U __cdecl Lua() { return wrapper; }
static U __cdecl Read(const char* path,U* env) {
    bool colors=!std::strcmp(path,"/lua/common/GameColors.lua");
    Check(colors || !std::strcmp(path,"/lua/ui/lobby/aitypes.lua"));
    U object[5]{};
    blueprint32::Get(wrapper,object,colors?trial.Palette():"lobby");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
static void __cdecl Display() {
    auto field=[](U offset) { return reinterpret_cast<Text*>(player+offset)->c_str(); };
    State(int(Word(player+0x24)),Byte(player+0x29),Byte(player+0x34),field(0x40),
          int(Word(player+0x1c)),int(Word(player+0x20)),field(0x78));
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xa31570,reinterpret_cast<void*>(Random));
    HookJump(0xc86030,reinterpret_cast<void*>(Display));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control color,selected;
    U settings[24]{};
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc6d930)==0x18f7000);
        Check(Call(0xc85cb0)==self);
        Call(0xc7a420,{},{0x18f7000});
        scene.Reset(true,true);
        gsmgame::Record game;
        U g=P(&game);
        for (U j=0;j<trial.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=30+j;
            Word(p+0x1c)=trial.Used(j);
            Byte(p+0x2b)=j&1;
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Word(0x18f60b4)=Call(0xad5420,{},{g,30});
        Word(self)=scene.Address();
        color.Init("color03");
        Word(color.Address()+0x50)=trial.Color();
        if (trial.HasColor()) scene.Add(color);
        Word(selected.Address()+0x48)=P(settings);
        Word(player+0x10)=30;
        Word(player+0x24)=trial.Team();
        Byte(player+0x29)=trial.Faction();
        Byte(player+0x34)=trial.Any();
        Byte(player+0x2a)=trial.Human();
        Word(player+0x1c)=77;
        Word(player+0x20)=78;
        Call(0x405770,{0,player+0x40},{P("Initial"),7});
        Call(0x405770,{0,player+0x78},{P(trial.Difficulty()),U(std::strlen(trial.Difficulty()))});
    }
    void Cycle(int row,bool reverse) {
        Word(self+0xb0)=row<0?0:selected.Address();
        settings[23]=row;
        Call(0xc872c0,{0,reverse});
        Check(!vm.Top());
    }
    ~Original() {
        Call(0xc85d30);
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishedit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishedit::Prepare();
    return skirmishedit::Run<skirmishedit::Original>(argc,argv);
}
