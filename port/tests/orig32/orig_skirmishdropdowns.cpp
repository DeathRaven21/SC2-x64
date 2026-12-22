#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishdropdowns_fixture.h"

namespace skirmishdropdowns {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper,adapter,methods[8];
static frontend32::Control* controls;
static std::string flags[Count];
static U __cdecl View() { return P(&adapter); }
static U __fastcall Width(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Width(); }
static U __fastcall Height(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Height(); }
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
static void __stdcall Mark(U p,U id) { Check(p==self);Show(id,controls[Panel].Flag(0x78)); }
static void __fastcall ShowCustom(U p,U,U show,int slot) {
    Check(p==0x18f5af8 && show);
    Custom(slot);
}
extern "C" __attribute__((used)) void __cdecl DropdownFlag(U p,const char* name) {
    for (U j=Swatch;j<Count;++j) if (p==controls[j].Address()) {
        flags[j]=name;
        return;
    }
    Check(false);
}
static __attribute__((naked)) void SetTexture() {
    asm volatile("pushl 4(%esp);pushl %edi;call _DropdownFlag;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    methods[6]=P(reinterpret_cast<void*>(Width));
    methods[7]=P(reinterpret_cast<void*>(Height));
    adapter=P(methods);
    HookJump(0x4332a0,reinterpret_cast<void*>(View));
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xc4b130,reinterpret_cast<void*>(Session));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xc71400,reinterpret_cast<void*>(Mark));
    HookJump(0xc33010,reinterpret_cast<void*>(ShowCustom));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetTexture));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[Count];
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U g=P(&game);
        Word(g+0x40)=trial.Owner();
        for (U j=0;j<4;++j) if (trial.Occupied(j)) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=j;
            Byte(p+0x29)=trial.Race(j);
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{g,19});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=19;
            Byte(P(&me)+0x28)=0;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,g,P(&me)});
        }
        Byte(0x18f5b19)=trial.CustomVisible();
        scene.Reset(true,true);
        controls=items;
        Word(self)=scene.Address();
        Word(self+0xbc)=41;
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(trial.Name(j).c_str());
            e.Flag(0x78)=trial.Visible(j);
            e.data[20]=U(-11);
            e.data[2]=trial.Left(j);
            e.data[3]=trial.Right(j);
            e.data[4]=trial.Top(j);
            e.data[5]=trial.Bottom(j);
            if (trial.Has(j)) scene.Add(e);
            flags[j].clear();
        }
        Call(0xb1ced0,{0,0,P("stale")},{items[NameList].Address()});
        items[NameList].data[52]=4;
        items[NameList].data[54]=1;
    }
    ~Original() {
        Call(0x40f410,{0,0,0,0,P(items[NameList].data+48)});
        Call(0xc6db60);
        U session=Session();
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Toggle() {
        constexpr U handlers[]{0xc7eaf0,0xc7f120,0xc7f590,0xc7fb60};
        U event[18]{};
        event[6]=trial.Key();
        bool result=frontend32::Dispatch(handlers[trial.Choice()],items[Source],event,trial.Argument().c_str());
        U visible=0;
        for (U j=0;j<Count;++j) if (items[j].Flag(0x78)) visible|=1u<<j;
        auto* p=items[Panel].data;
        auto* list=items[NameList].data;
        State(result,visible,int(p[20]),p[2],p[4],p[3],p[5],Word(self+0xbc),int(list[52]),list[54]);
        for (U text=list[49];text!=list[50];text+=28) Field(reinterpret_cast<Text*>(text)->c_str());
        for (U j=Swatch;j<Count;++j) Field(flags[j].c_str());
        Check(!vm.Top());
    }
};
} // namespace skirmishdropdowns
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishdropdowns::Prepare();
    return skirmishdropdowns::Run<skirmishdropdowns::Original>(argc,argv);
}
