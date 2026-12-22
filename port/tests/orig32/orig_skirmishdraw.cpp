#include "frontend_scene.h"
#include "blueprint.h"
#include "../skirmishdraw_fixture.h"

namespace skirmishdraw {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7108,player=self+8;
static U wrapper;
static std::string values[Count];
static frontend32::Control* controls;
static U IdOf(U p) {
    for (U j=0;j<Count;++j) if (controls[j].Address()==p) return j;
    Check(false);
    return Count;
}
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
    Check(!a && !b);
    values[IdOf(p)].assign(text->c_str(),text->size);
}
extern "C" __attribute__((used)) void __cdecl PlayerMenuImage(U p,const char* name) {
    auto j=IdOf(p);
    Check(j==Faction || j==Color);
    values[j]=name;
}
static __attribute__((naked)) void SetTexture() {
    asm volatile("pushl 4(%esp);pushl %edi;call _PlayerMenuImage;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    frontend32::refresh=[](U p) { Refresh(IdOf(p),Word(p+0x98)); };
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetTexture));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[Count];
    U definitions[Left][24]{},children[Left][9]{};
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc85cb0)==self);
        scene.Reset(true,true);
        controls=items;
        Word(self)=scene.Address();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(Name(j).c_str());
            e.Flag(0x78)=true;
            values[j]=j==Color || j==Faction?"":"old";
            if (j<Left) {
                definitions[j][23]=trial.Position(j);
                e.data[18]=P(definitions[j]);
                e.data[0x98/4]=trial.State(j);
                e.data[10]=e.data[11]=P(children[j]);
                e.data[12]=P(children[j]+9);
            }
            if (auto parent=Parent(j);parent>=0) {
                auto& row=items[parent];
                Check(row.data[11]<row.data[12]);
                Word(row.data[11])=e.Address();
                row.data[11]+=4;
                e.data[16]=row.Address();
            }
            scene.Add(e);
        }
        Word(self+0xb0)=items[trial.Selected()].Address();
        Word(items[Color].Address()+0x50)=U(-8);
        Word(player+0x24)=trial.Team();
        Byte(player+0x29)=trial.WhichFaction();
        Byte(player+0x34)=trial.Any();
        Byte(player+0x2a)=trial.Human();
        Word(player+0x20)=trial.ColorIndex();
        Call(0x405770,{0,player+0x40},{P(trial.Player()),U(std::strlen(trial.Player()))});
        Call(0x405770,{0,player+0x78},{P(trial.Difficulty()),U(std::strlen(trial.Difficulty()))});
    }
    void Show() { Call(0xc86030); }
    void DumpState() {
        U mask[2]{};
        for (U j=0;j<Count;++j) if (items[j].Flag(0x78)) mask[j/32]|=1u<<(j%32);
        Dump(Word(items[Color].Address()+0x50),mask[0],mask[1]);
        for (U j=Key;j<Count;++j) Field(values[j]);
        Check(!vm.Top());
    }
    ~Original() { Call(0xc85d30); }
};
} // namespace skirmishdraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishdraw::Prepare();
    return skirmishdraw::Run<skirmishdraw::Original>(argc,argv);
}
