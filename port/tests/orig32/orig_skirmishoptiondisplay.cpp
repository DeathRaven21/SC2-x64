#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishoptiondisplay_fixture.h"

namespace skirmishoptiondisplay {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper;
static frontend32::Control* controls;
static std::string labels[MapList];
static U __cdecl Lua() { return wrapper; }
static U __cdecl NoPrefs() { return 0; }
static Text& String(U p) { return *reinterpret_cast<Text*>(p); }
static void Assign(U p,const char* value) { Call(0x405770,{0,p},{P(value),U(std::strlen(value))}); }
static void __stdcall SetLabel(U p,const Text* text,U a,U b) {
    Check(!a && !b);
    for (U j=First;j<MapList;++j) if (p==controls[j].Address()) {
        labels[j]=text->c_str();
        return;
    }
    Check(false);
}
static void __stdcall DisplayMap(U p) { Check(p==self);Preview(String(self+0x9c).c_str()); }
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Localize;
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0xaca9b0,reinterpret_cast<void*>(NoPrefs));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xc809d0,reinterpret_cast<void*>(DisplayMap));
}
struct Original {
    script32::State vm;
    frontend32::Scene scene;
    frontend32::Control items[Count],mic[8];
    U map[0x118/4]{},methods[18]{},font[14]{};
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
        Check(!vm.Run(trial.Build().c_str()));
        Check(Call(0xc6d930)==self);
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Byte(0x18ca540)=trial.Controller();
        controls=items;
        for (U j=0;j<8;++j) {
            mic[j].Init(("p"+std::to_string(j+1)+"_micon").c_str());
            scene.Add(mic[j]);
        }
        for (U j=0;j<Count;++j) {
            items[j].Init(Name(j).c_str());
            if (j<MapList) labels[j]="old";
            if (trial.Has(j)) scene.Add(items[j]);
        }
        auto* list=items[MapList].data;
        list[2]=10;list[3]=140;list[4]=10;list[5]=trial.Height()+10;
        methods[17]=0xb1d5c0;
        list[0]=P(methods);
        font[5]=floats::Bits(13.5f);
        font[9]=floats::Bits(2.5f);
        list[47]=P(font);
        for (U j=0;j<11;++j) Call(0xb1ced0,{0,0,P(trial.Title(j).c_str())},{P(list)});
        list[52]=U(-1);
        list[54]=trial.FirstRow();
        stats32::Init(String(P(map)+0x70),trial.Row()>10?"Missing":trial.Title(trial.Row()).c_str());
        if (trial.Map()) Word(self+0x20)=P(map);
        Call(0xc6dd80,{},{self});
        Assign(self+0x9c,"map_before");
    }
    ~Original() {
        stats32::Take(String(P(map)+0x70));
        Call(0x40f410,{0,0,0,0,P(items[MapList].data+48)});
        Call(0xc6db60);
    }
    void Copy(U row) {
        U raw[0xa8/4]{};
        U source=Word(self+0x28)+row*0xa8;
        Check(source<Word(self+0x2c));
        U copied=Call(0xc77270,{0,source},{P(raw)});
        Check(copied==P(raw) && Word(copied+0x9c)!=Word(source+0x9c));
        Value(int(raw[2]));Value(int(raw[1]));Value(int(raw[0]));
        for (U j=0;j<5;++j) Label(String(copied+0xc+j*28).c_str());
        for (U it=Word(copied+0x9c);it!=Word(copied+0xa0);it+=0x54)
            for (U j=0;j<3;++j) Label(String(it+j*28).c_str());
        Assign(Word(copied+0x9c)+0x1c,"changed");
        Check(std::strcmp(String(Word(source+0x9c)+0x1c).c_str(),"changed")!=0);
        Call(0xc6efd0,{},{copied});
    }
    void Display() {
        gsmgame::Record game;
        U g=P(&game);
        Assign(g+0xa0,trial.Victory());
        Word(g+0xfc)=trial.UnitCap();
        Assign(g+0xe0,trial.Spawn());
        Assign(g+0x138,trial.Delay());
        Assign(g+0x100,trial.Fog());
        Word(g+0xd8)=trial.Speed();
        Byte(g+0xdc)=trial.Enabled(6);
        Byte(g+0xd0)=trial.Enabled(7);
        Byte(g+0x154)=trial.Enabled(8);
        Assign(g+0x11c,trial.Prebuilt());
        Call(0xc76cc0,{},{self,g});
        auto* list=items[MapList].data;
        State(int(list[52]),list[54],String(self+0x9c).c_str());
        for (U p=Word(self+0x28);p!=Word(self+0x2c);p+=0xa8) Value(int(Word(p)));
        for (auto& label:labels) Label(label);
        Check(!vm.Top());
    }
};
} // namespace skirmishoptiondisplay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    skirmishoptiondisplay::Prepare();
    return skirmishoptiondisplay::Run<skirmishoptiondisplay::Original>(argc,argv);
}
