#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../skirmishpad_fixture.h"

namespace skirmishpad {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper,methods[8],catalog[16],mapsData[3][0x114/4];
static U __cdecl Valid() { return 1; }
static U __cdecl Session() { return Word(0x18f60b4); }
static U __cdecl Catalog() { return P(catalog); }
static U __cdecl Lua() { return wrapper; }
static U __cdecl NoPrefs() { return 0; }
static U __cdecl Read(const char* path,U* env) {
    Check(!std::strcmp(path,"/lua/ui/lobby/aitypes.lua"));
    U object[5]{};
    blueprint32::Get(wrapper,object,"lobby");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
static void __stdcall SelectSeat(U p,int index) { Check(p==self);Seat(index); }
static void __stdcall OptionsApply(U p,U,U initial) {
    Check(p==self && !initial);
    U option=Word(self+0x28);
    Options(int(Word(option)),int(Word(option+0xa8)));
}
static void __stdcall OptionsDisplay(U p,U) { Check(p==self); }
static void __stdcall ShowMap(U p) { Check(p==self);Map(); }
static U __fastcall SubmitMap(U p,U,U game,U id) {
    Check(p==Session());
    Submit(id,reinterpret_cast<Text*>(game+0x48)->c_str(),reinterpret_cast<Text*>(game+0x64)->c_str());
    return 1;
}
static U __fastcall SubmitPlayer(U p,U,U player,U index) {
    Check(p==Session() && index==19);
    Start(Word(player+0x10),Byte(player+0x35));
    return 1;
}
static U __cdecl Publish() { return 0; }
static U __stdcall Remove(U,U reason) { Check(reason==2);return 0; }
static void __stdcall Mark(U p,U id) { Check(p==self);ShowStarts(id); }
static void __fastcall Cue(U p,U,const Text* path) { Check(p==0x18f0c20);Sound(path->c_str()); }
static void __fastcall Open(U p,U,U show) { Check(p==0x18f6de8 && show);Exclusions(); }
static void __fastcall MainMenu(U p,U,U show) { Check(p==0x18f6ae8);Main(show); }
static void __fastcall Cancel(U p) { Check(p==Session());Leave(); }
static void __stdcall Confirm(U,U,U yes,U,U no,U third,U other,U tutorial,U waiting,U pause) {
    Check(yes==0xc7de70 && !no && !third && !other && !tutorial && !waiting && pause);
    Dialog();
}
extern "C" __attribute__((used)) void __cdecl PadOpenSeat(U mode,U p,U added) {
    Popup(mode,Word(p+0x10),added);
}
static __attribute__((naked)) void Editor() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %eax;call _PadOpenSeat;addl $12,%esp;ret $8");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=[](const char*,const char* key) { return std::string(key); };
    frontend32::refresh=[](U p) { Refresh(reinterpret_cast<Text*>(p+0x58)->c_str(),Word(p+0x98)); };
    methods[7]=P(reinterpret_cast<void*>(Cue));
    Word(0x18f0c20)=P(methods);
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xc4b130,reinterpret_cast<void*>(Session));
    HookJump(0xaff250,reinterpret_cast<void*>(Catalog));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0xaca9b0,reinterpret_cast<void*>(NoPrefs));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xc75d40,reinterpret_cast<void*>(SelectSeat));
    HookJump(0xc77430,reinterpret_cast<void*>(OptionsApply));
    HookJump(0xc76cc0,reinterpret_cast<void*>(OptionsDisplay));
    HookJump(0xc809d0,reinterpret_cast<void*>(ShowMap));
    HookJump(0xad6760,reinterpret_cast<void*>(SubmitMap));
    HookJump(0xad65f0,reinterpret_cast<void*>(SubmitPlayer));
    HookJump(0xaee4c0,reinterpret_cast<void*>(Publish));
    HookJump(0xaeb360,reinterpret_cast<void*>(Remove));
    HookJump(0xc71400,reinterpret_cast<void*>(Mark));
    HookJump(0xc6a390,reinterpret_cast<void*>(Open));
    HookJump(0xc59130,reinterpret_cast<void*>(MainMenu));
    HookJump(0xad6280,reinterpret_cast<void*>(Cancel));
    HookJump(0xc7c6f0,reinterpret_cast<void*>(Launch));
    HookJump(0xc88080,reinterpret_cast<void*>(Confirm));
    HookJump(0xc85fe0,reinterpret_cast<void*>(Editor));
    for (U j=0;j<3;++j) {
        auto* strings=reinterpret_cast<Text*>(mapsData[j]);
        stats32::Init(strings[0],maps[j]);
        stats32::Init(strings[2],Path(j).c_str());
    }
    catalog[1]=P(mapsData);
    catalog[2]=P(mapsData+3);
}
static void Finish() {
    for (auto& map:mapsData) for (U j:{0,2}) stats32::Take(reinterpret_cast<Text*>(map)[j]);
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count],group;
    U children[2]{},bdf[24]{};
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U g=P(&game);
        Byte(g+0x80)=4;
        for (U j=0;j<4;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=19+j;
            Byte(p+0x28)=Byte(p+0x35)=j;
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
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Byte(0x18ca540)=1;
        group.data[10]=P(children);
        group.data[11]=group.data[12]=P(children+2);
        bdf[23]=trial.Index();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.Init(trial.Name(j));
            e.Flag(0x78)=1;
            U y=j==Target?40:140;
            e.data[2]=0;e.data[3]=120;e.data[4]=y;e.data[5]=y+30;
            e.data[18]=P(bdf);
            if (j!=Context) {
                children[j]=e.Address();
                e.data[16]=group.Address();
            }
            scene.Add(e);
        }
        Call(0xc6dd80,{},{self});
        Word(self+0x38)=items[Origin].Address();
        Word(self+0x34)=trial.Row();
        Byte(self+0x3c)=trial.Blocked();
        Byte(self+0x50)=trial.Multi();
        Word(self+0x20)=P(mapsData[trial.InitialMap()]);
        Word(self+0xbc)=19+trial.Row()-4;
    }
    ~Original() {
        Call(0xc6db60);
        U s=Session();
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
    void Input() {
        U event[18]{U(trial.Type())};
        event[10]=trial.Axis();
        event[11]=(U(trial.X())&65535)|(U(trial.Y())<<16);
        event[12]=U(trial.SampleY())<<16;
        event[13]=trial.Trigger();
        event[14]=trial.Pressed();
        bool result=frontend32::Dispatch(trial.Button()?0xc7e660:0xc7dec0,items[Origin],event,
                                         "pad action argument");
        U mask=0,end=Word(Session()+0x34);
        for (U it=Word(end);it!=end;Call(0xa7c7d0,{0,0,P(&it)})) mask|=1u<<Byte(it+0xc);
        State(result,Word(self+0x34),Byte(self+0x3c),Word(self+0xbc),mask);
    }
};
} // namespace skirmishpad
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    script32::State vm;
    skirmishpad::Prepare();
    skirmishpad::wrapper=P(vm.wrapper);
    skirmishpad::Check(!vm.Run(skirmishpad::script));
    int result=skirmishpad::Run<skirmishpad::Original>(argc,argv);
    skirmishpad::Check(!vm.Top());
    skirmishpad::Finish();
    return result;
}
