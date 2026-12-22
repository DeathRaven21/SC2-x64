#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishmapui_fixture.h"

namespace skirmishmapui {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U setup[16]{},data[5][0x114/4]{},packNode;
static double points[4][2]{};
static std::string values[4];
static U __cdecl Catalog() { return P(setup); }
static U __cdecl Valid() { return trial.Valid(); }
static U __fastcall Submit(U p,U,U game,U id) {
    Check(p==Word(0x18f60b4));
    U ready=0;
    U end=Word(game+0x1c);
    for (U it=Word(end);it!=end;Call(0xa7c7d0,{0,0,P(&it)}))
        if (Byte(it+0x3d)) ready|=1u<<Byte(it+0xc);
    Submitted(reinterpret_cast<Text*>(game+0x48)->c_str(),reinterpret_cast<Text*>(game+0x64)->c_str(),id,ready);
    return 1;
}
extern "C" __attribute__((used)) U __cdecl MapPackLookup(U* result,int* pack) {
    *result=trial.Pack(*pack)?P(&packNode):setup[9];
    return P(result);
}
static __attribute__((naked)) void Pack() {
    asm volatile("pushl 4(%esp);pushl %eax;call _MapPackLookup;addl $8,%esp;ret $4");
}
static void Set(U p,const char* text) {
    auto* key=reinterpret_cast<Text*>(p+0x58)->c_str();
    for (int i=0;i<4;++i) if (!std::strcmp(controls[i],key)) {
        values[i]=text;
        return;
    }
    Check(false);
}
static void __stdcall SetLabel(U p,const Text* value,U a,U b) {
    Check(!a && !b);
    Set(p,value->c_str());
}
extern "C" __attribute__((used)) void __cdecl MapImagePath(U p,const char* path) { Set(p,path); }
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _MapImagePath;addl $8,%esp;ret $4");
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Loc;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xaff250,reinterpret_cast<void*>(Catalog));
    HookJump(0xad6760,reinterpret_cast<void*>(Submit));
    HookJump(0x5e09b0,reinterpret_cast<void*>(Pack));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetImage));
    for (int i=0;i<4;++i) {
        points[i][0]=xs[i];
        points[i][1]=zs[i];
    }
    for (int i=0;i<5;++i) {
        auto stem=Stem(i);
        auto* strings=reinterpret_cast<Text*>(data[i]);
        stats32::Init(strings[0],maps[i]);
        stats32::Init(strings[2],(stem+"_scenario.lua").c_str());
        stats32::Init(strings[3],(stem+"_save.lua").c_str());
        stats32::Init(strings[4],titles[i]);
        stats32::Init(strings[6],(stem+"_PC_mapshot.dds").c_str());
        stats32::Init(strings[7],(stem+".minimap.dds").c_str());
        data[i][0xe0/4]=512;
        data[i][0xe4/4]=256;
        data[i][0xe8/4]=counts[i];
        data[i][0x100/4]=P(points);
        data[i][0x104/4]=P(points+counts[i]);
        data[i][0x10c/4]=packs[i];
    }
    setup[1]=P(data);setup[2]=setup[5]=P(data+4);setup[6]=P(data+5);
}
static void Finish() {
    for (auto& entry:data)
        for (int index:{0,2,3,4,6,7}) stats32::Take(reinterpret_cast<Text*>(entry)[index]);
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control items[Count];
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        U p=P(&game);
        Call(0x405770,{0,p+0x48},{P(trial.SessionMap()),U(std::strlen(trial.SessionMap()))});
        Call(0x405770,{0,p+0xe0},{P(trial.Spawn()),U(std::strlen(trial.Spawn()))});
        for (U j=0;j<3;++j) {
            gsmgame::PlayerPair pair{j,{}};
            Word(P(&pair.data)+0x10)=37+j;
            Byte(P(&pair.data)+0x28)=j;
            Byte(P(&pair.data)+0x2d)=trial.Ready(j);
            U out[2]{};
            Check(Call(0xadd560,{p+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        if (trial.Host()) Word(0x18f60b4)=Call(0xad5420,{},{p,37});
        else {
            gsmplayer::Record me;
            Word(P(&me)+0x10)=37;
            auto s=Word(0x18f60b4)=Call(0xad53c0);
            Call(0xad8d50,{0,s},{1,p,P(&me)});
        }
        scene.Reset(true,true);
        Word(self)=scene.Address();
        Word(self+0x20)=P(data[trial.Initial()]);
        Byte(self+0x50)=trial.Multiplayer();
        Byte(0x18ca540)=trial.Controller();
        values[0]=values[1]="before";
        values[2]=values[3]="";
        for (int j=0;j<Count;++j) {
            auto& item=items[j];
            item.Init(controls[j]);
            auto r=trial.Rect(j);
            item.data[2]=r[0];item.data[3]=r[2];item.data[4]=r[1];item.data[5]=r[3];
            item.Flag(0x78)=trial.Visible(j);
            if (trial.Has(j)) scene.Add(item);
        }
    }
    ~Original() {
        Call(0x40f410,{0,0,0,0,items[List].Address()+0xc0});
        Call(0xc6db60);
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void ListMaps() {
        Call(0xc81460,{self});
        Call(0xc81460,{self});
        U p=items[List].Address();
        for (U entry=Word(p+0xc4);entry!=Word(p+0xc8);entry+=28) Item(reinterpret_cast<Text*>(entry)->c_str());
    }
    void Display() { Call(0xc809d0,{},{self}); }
    void Resize() { Call(0xc713d0); }
    void Cycle(bool next) { Call(next?0xc784c0:0xc78640,{},{self}); }
    void Apply() { Call(0xc71280,{0,self}); }
    void Select(int index) { Call(0xc812a0,{0,U(index)}); }
    void Sync() { Call(0xc78240,{},{self}); }
    void Locked() { Call(0xc81000,{},{self}); }
    void Dump() {
        U mask=0;
        for (int j=0;j<Count;++j) if (items[j].Flag(0x78)) mask|=1u<<j;
        auto* map=reinterpret_cast<Text*>(Word(self+0x20));
        State(map?map->c_str():nullptr,reinterpret_cast<Text*>(self+0x9c)->c_str(),mask,values);
        for (int j=First;j<First+4;++j) {
            auto* r=items[j].data;
            Rect(int(r[2]),int(r[4]),int(r[3]),int(r[5]));
        }
    }
};
} // namespace skirmishmapui
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishmapui::Prepare();
    int code=skirmishmapui::Run<skirmishmapui::Original>(argc,argv);
    skirmishmapui::Finish();
    return code;
}
