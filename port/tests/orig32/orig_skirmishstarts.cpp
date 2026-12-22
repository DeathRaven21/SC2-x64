#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishstarts_fixture.h"

namespace skirmishstarts {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static char current[images];
static std::string queue;
static U __cdecl Valid() { return trial.Valid(); }
static U __cdecl Session() { return Word(0x18f60b4); }
static U __cdecl Publish() { return 0; }
static U __stdcall Remove(U,U reason) { Check(reason==2);return 0; }
static U __fastcall Update(U p,U,U player,U index) {
    Check(p==Session() && index==19);
    Submit(Word(player+0x10),Byte(player+0x2a),reinterpret_cast<Text*>(player+0x78)->c_str());
    return 1;
}
extern "C" __attribute__((used)) void __cdecl StartPositionImage(U p,const char* name) {
    auto key=reinterpret_cast<Text*>(p+0x58)->c_str();
    for (U j=0;j<images;++j) if (Image(j)==key) {
        current[j]=Texture(name);
        queue+=current[j];
        return;
    }
    Check(false);
}
static __attribute__((naked)) void TexturePath() {
    asm volatile("pushl 4(%esp);pushl %edi;call _StartPositionImage;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xc4b130,reinterpret_cast<void*>(Session));
    HookJump(0xb17f00,reinterpret_cast<void*>(TexturePath));
    HookJump(0xad65f0,reinterpret_cast<void*>(Update));
    HookJump(0xaee4c0,reinterpret_cast<void*>(Publish));
    HookJump(0xaeb360,reinterpret_cast<void*>(Remove));
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control names[rows],rings[images];
    Original() {
        Check(Call(0xc6d930)==self);
        scene.Reset(true,true);
        gsmgame::Record game;
        U g=P(&game);
        Byte(g+0x24)=trial.SlotCount();
        Byte(g+0x80)=trial.Capacity();
        Call(0x405770,{0,g+0xe0},{P(trial.Spawn()),U(std::strlen(trial.Spawn()))});
        for (U j=0;j<rows;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=j;
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            Byte(p+0x35)=trial.Pos(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
            names[j].Init(Label(j).c_str());
            Word(names[j].Address()+0xe8)=0xffabcdef;
            scene.Add(names[j]);
        }
        for (U j=0;j<images;++j) {
            current[j]='-';
            if (!trial.Ring(j)) continue;
            rings[j].Init(Image(j).c_str());
            scene.Add(rings[j]);
        }
        Word(0x18f60b4)=Call(0xad5420,{},{g,19});
        Byte(0x18ca540)=trial.Controller();
        Word(self)=scene.Address();
        Byte(self+0x9a)=trial.Active();
        Word(self+0xbc)=trial.Selected();
    }
    void Starts(U selected) { Call(0xc71400,{},{self,selected}); }
    void Apply() {
        gsmplayer::Record player;
        U p=P(&player);
        Check(Call(0xc758d0,{0,0,0,0,0,trial.Target()},{p})&255);
        Byte(p+0x29)=trial.Faction();
        Call(0x405770,{0,p+0x40},{P(trial.Name()),U(std::strlen(trial.Name()))});
        const char* difficulty=trial.Empty()?"":"hard";
        Call(0x405770,{0,p+0x78},{P(difficulty),U(std::strlen(difficulty))});
        U args[42]{self};
        // This call takes the player by value and destroys its copy.
        Call(0xa7c5b0,{0,p},{P(args+1)});
        Regs regs{};
        call_orig(0xc75710,&regs,args,42);
    }
    void DumpState() {
        Dump(Word(self+0xbc),Word(self+0x4c),Word(Session()+0x38));
        for (auto& e:names) std::printf(" %08x",Word(e.Address()+0xe8));
        std::printf(" ");
        for (char c:current) std::putchar(c);
        std::printf(" %s",queue.c_str());
        queue.clear();
    }
    ~Original() {
        Call(0xc6db60);
        U session=Session();
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishstarts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishstarts::Prepare();
    return skirmishstarts::Run<skirmishstarts::Original>(argc,argv);
}
