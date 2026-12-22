#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishoptionlist_fixture.h"

namespace skirmishoptionlist {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper,adapter,methods[8];
static U __cdecl View() { return P(&adapter); }
static int __fastcall Width(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Width(); }
static int __fastcall Height(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Height(); }
static U __cdecl Valid() { return 1; }
static U __cdecl Lua() { return wrapper; }
static U __cdecl NoPrefs() { return 0; }
static void __stdcall Options(U owner,U game,U initial) {
    Check(owner==self);
    Apply(initial,int(Word(game+0xfc)));
    Word(game+0xfc)=768;
}
static void __stdcall DisplayOptions(U owner,U game) {
    Check(owner==self);
    Display(int(Word(game+0xfc)));
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    methods[6]=P(reinterpret_cast<void*>(Width));
    methods[7]=P(reinterpret_cast<void*>(Height));
    adapter=P(methods);
    HookJump(0x4332a0,reinterpret_cast<void*>(View));
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0xaca9b0,reinterpret_cast<void*>(NoPrefs));
    HookJump(0xc77430,reinterpret_cast<void*>(Options));
    HookJump(0xc76cc0,reinterpret_cast<void*>(DisplayOptions));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[Count],mic[8];
    U font[10]{};
    Text key{};
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(!vm.Run(("build("+std::to_string(trial.i)+")").c_str()));
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U g=P(&game);
        Word(g+0xfc)=500;
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{g,19});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=19;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,g,P(&me)});
        }
        scene.Reset(true,true);
        Word(self)=scene.Address();
        for (U j=0;j<8;++j) {
            mic[j].Init(("p"+std::to_string(j+1)+"_micon").c_str());
            scene.Add(mic[j]);
        }
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(names[j]);
            e.Flag(0x78)=j!=List || trial.Visible();
            e.data[21]=j==List && trial.ListSource()?10:7;
            if (j!=List || trial.HasList()) scene.Add(e);
        }
        auto* a=items[Label].data;
        a[2]=trial.Left();a[3]=trial.Left()+100;a[4]=23;a[5]=53;
        auto* list=items[List].data;
        list[2]=18;list[3]=198;list[4]=16;list[5]=156;
        list[20]=2;
        font[5]=floats::Bits(trial.Font());
        font[9]=floats::Bits(trial.Leading());
        list[47]=P(font);
        Call(0xb1ced0,{0,0,P("stale")},{P(list)});
        list[52]=5;
        list[54]=3;
        stats32::Init(key,trial.Option());
        Call(0xc6dd80,{},{self});
    }
    ~Original() {
        stats32::Take(key);
        Call(0x40f410,{0,0,0,0,P(items[List].data+48)});
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void LookupOption() {
        U row=Call(0xc77dd0,{0,0,0,0,0,P(&key)},{self});
        Text output{};
        Check(Call(0xc77e20,{0,0,U(trial.Index())},{P(&output)})==P(&output));
        Lookup(row?int((row-Word(self+0x28))/0xa8):-1,output.c_str());
        stats32::Take(output);
    }
    void Values() {
        for (U p=Word(self+0x28);p!=Word(self+0x2c);p+=0xa8) Value(int(Word(p)));
        Check(!vm.Top());
    }
    void Act(U handler,Id source,int keyCode) {
        U event[18]{};
        event[6]=U(keyCode);
        bool result=frontend32::Dispatch(handler,items[source],event,trial.Argument().c_str());
        auto* p=items[List].data;
        State(result,items[List].Flag(0x78),items[Other].Flag(0x78),int(p[20]),int(p[52]),p[54],
              int(p[2]),int(p[4]),int(p[3]),int(p[5]));
        for (U text=p[49];text!=p[50];text+=28) Choice(reinterpret_cast<Text*>(text)->c_str());
        Values();
    }
    void Show() { Act(0xc80460,Label,trial.Key()); }
    void Select() { items[List].data[52]=U(trial.Selected());Act(0xc805e0,List,trial.SelectKey()); }
    void Cycle(bool next) {
        Call(next?0xc78080:0xc78160,{0,0,0,0,0,P(&key)},{self});
        Values();
    }
};
} // namespace skirmishoptionlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishoptionlist::Prepare();
    return skirmishoptionlist::Run<skirmishoptionlist::Original>(argc,argv);
}
