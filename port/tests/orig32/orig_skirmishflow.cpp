#include "frontend_scene.h"
#include "blueprint.h"
#include "gsm_game.h"
#include "../skirmishflow_fixture.h"

namespace skirmishflow {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static U wrapper,prefs,vt[19],setup[14],maps[2][0x114/4];
static std::string labels[3];
static U __cdecl Lua() { return wrapper; }
static U __cdecl Prefs() { return Byte(self+0x98)?P(&prefs):0; }
static U __fastcall Read(U owner,U,U* value,Text* key) {
    Check(owner==P(&prefs) && !std::strcmp(key->c_str(),"profile"));
    std::memset(value,0,20);
    blueprint32::Get(wrapper,value,key->c_str());
    return P(value);
}
static int __fastcall GetInt(U owner,U,Text* key,int fallback) {
    Check(owner==P(&prefs));
    return Integer(key->c_str(),fallback);
}
static void __fastcall Store(U owner,U,Text* key,U root) {
    Check(owner==P(&prefs) && Word(root+4)==5);
    std::printf(" store(%s)",key->c_str());
}
static U __cdecl Valid() { return trial.Current(); }
static U __cdecl Catalog() { return P(setup); }
static U __stdcall Last(U address) {
    Check(address==P(setup));
    return setup[0x2c/4]=trial.Maps()?P(maps[1]):0;
}
static void __stdcall Load(U address,U yes,U dlc) {
    Check(address==P(setup) && yes);
    Service("load",dlc);
}
static U __stdcall Packs(U dlc) { Service("packs",dlc);return trial.Packs(); }
static void __stdcall Prompt(const char* msg,const char* ok,U a,U b,U c,U d,U e,U f,U g,U h) {
    Check(!a && !b && !c && !d && !e && !f && !g && h);
    Warning(msg,ok);
}
static void __stdcall Toggle(U active) { Service("dialog",active); }
static void __stdcall Selector(U show) { Check(!show);std::printf(" selector"); }
static void __stdcall Exclusions(U show) { Check(!show);std::printf(" exclusions"); }
static void __cdecl Shown(U scene) { Check(scene==Word(self));mainmenu::Transition(true); }
static void __cdecl Hidden(U scene) { Check(scene==Word(self));mainmenu::Transition(false); }
static void __stdcall Label(U ptr,const Text* text,U a,U b) {
    Check(!a && !b);
    auto* key=reinterpret_cast<Text*>(ptr+0x58)->c_str();
    for (U i=0;i<3;++i) if (!std::strcmp(key,names[i])) {
        labels[i].assign(text->c_str(),text->size);
        return;
    }
    Check(false);
}
static void __fastcall Prepare(Text* name) { Texture(name->c_str()); }
static void __stdcall AddResize(U f) { Check(f==0xc713d0);Service("resize",true); }
static void __stdcall DropResize(U f) { Check(f==0xc713d0);Service("resize",false); }
static void __cdecl AddSession() { Service("session",true); }
static void __cdecl DropSession() { Service("session",false); }
static void __cdecl AddActions() { Service("actions",true); }
static void __cdecl DropActions() { Service("actions",false); }
static void __stdcall AddFrame(U f) { Check(f==0xc706f0);Service("frame",true); }
static void __stdcall DropFrame(U f) { Check(f==0xc706f0);Service("frame",false); }
static void __stdcall AddSpeaking(U f) { Check(f==0xc71180);Service("speaking",true); }
static void __stdcall DropSpeaking(U f) { Check(f==0xc71180);Service("speaking",false); }
static void __cdecl Apply() { std::printf(" apply"); }
static void __stdcall Display(U owner) {
    Check(owner==self);
    U selected=Word(self+0x20);
    Scene(selected?reinterpret_cast<Text*>(selected)->c_str():nullptr);
}
static void __cdecl Fill() { std::printf(" fill"); }
static void __stdcall Players(U owner) { Check(owner==self);std::printf(" players"); }
static void __cdecl Host() { std::printf(" host"); }
static void __stdcall Seat(U owner,int id) { Check(owner==self);Select(id); }
static void __stdcall Options(U owner,U,U apply) { Check(owner==self);Service("options",apply); }
static void __stdcall DisplayOptions(U owner,U game) {
    Check(owner==self);
    std::printf(" settings(%s)",reinterpret_cast<Text*>(game+0x84)->c_str());
}
struct Player { U words[41]; };
static void __stdcall Send(U owner,Player player) {
    Check(owner==self);
    Submit(player.words[4],Byte(P(&player)+0x3c));
    Call(0xa7c6f0,{},{P(&player)});
}
struct Original {
    script32::State vm;
    frontend32::Scene scene,backdrop;
    frontend32::Control items[Count],rings;
    U manager=0;
    Original() {
        frontend32::Prepare();
        frontend32::localize=Lookup;
        frontend32::refresh=[](U p) {
            Check(!std::strcmp(reinterpret_cast<Text*>(p+0x58)->c_str(),names[Mic]));
            std::printf(" refresh");
        };
        frontend32::focus=[](U p) {
            Focus(p==0x18f6020?"default":reinterpret_cast<Text*>(p+0x58)->c_str());
        };
        wrapper=P(vm.wrapper);
        prefs=P(vt);
        vt[4]=P(reinterpret_cast<void*>(GetInt));
        vt[16]=P(reinterpret_cast<void*>(Read));
        vt[18]=P(reinterpret_cast<void*>(Store));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Prefs));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xaff250,reinterpret_cast<void*>(Catalog));
        HookJump(0xac1a50,reinterpret_cast<void*>(Last));
        HookJump(0xac1c80,reinterpret_cast<void*>(Load));
        HookJump(0xac16f0,reinterpret_cast<void*>(Packs));
        HookJump(0xc88080,reinterpret_cast<void*>(Prompt));
        HookJump(0xc87f20,reinterpret_cast<void*>(Toggle));
        HookJump(0xc85e80,reinterpret_cast<void*>(Selector));
        HookJump(0xc6a390,reinterpret_cast<void*>(Exclusions));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xb28260,reinterpret_cast<void*>(Prepare));
        HookJump(0xb27670,reinterpret_cast<void*>(AddResize));
        HookJump(0xb27710,reinterpret_cast<void*>(DropResize));
        HookJump(0xc700e0,reinterpret_cast<void*>(AddSession));
        HookJump(0xc70270,reinterpret_cast<void*>(DropSession));
        HookJump(0xc70400,reinterpret_cast<void*>(AddActions));
        HookJump(0xc705a0,reinterpret_cast<void*>(DropActions));
        HookJump(0xb27530,reinterpret_cast<void*>(AddFrame));
        HookJump(0xb275d0,reinterpret_cast<void*>(DropFrame));
        HookJump(0xa9ace0,reinterpret_cast<void*>(AddSpeaking));
        HookJump(0xa9ad20,reinterpret_cast<void*>(DropSpeaking));
        HookJump(0xc71280,reinterpret_cast<void*>(Apply));
        HookJump(0xc809d0,reinterpret_cast<void*>(Display));
        HookJump(0xc81460,reinterpret_cast<void*>(Fill));
        HookJump(0xc71850,reinterpret_cast<void*>(Players));
        HookJump(0xc75b20,reinterpret_cast<void*>(Host));
        HookJump(0xc75d40,reinterpret_cast<void*>(Seat));
        HookJump(0xc77430,reinterpret_cast<void*>(Options));
        HookJump(0xc76cc0,reinterpret_cast<void*>(DisplayOptions));
        HookJump(0xc75710,reinterpret_cast<void*>(Send));
        for (U i=0;i<Count;++i) items[i].Init(names[i]);
        for (int j=0;j<4;++j) stats32::Init(*reinterpret_cast<Text*>(items[Mic].data+40+7*j),"");
        rings.Init("g_rings");
        backdrop.Reset(true,true);
        backdrop.Add(rings);
        stats32::Init(*reinterpret_cast<Text*>(maps[0]),"alpha");
        stats32::Init(*reinterpret_cast<Text*>(maps[1]),"beta");
        Check(!vm.Run(script));
    }
    ~Original() {
        for (int j=0;j<4;++j) stats32::Take(*reinterpret_cast<Text*>(items[Mic].data+40+7*j));
        for (auto& m:maps) stats32::Take(*reinterpret_cast<Text*>(m));
        Word(0x18f60dc)=Word(0x18ca770)=Word(0x18ca66c)=0;
    }
    void Start() {
        Check(!vm.Run(("setup("+std::to_string(trial.i)+")").c_str()));
        Check(Call(0xc6d930)==self);
        manager=Call(0xad53c0);
        if (trial.Hosting()) {
            gsmgame::Record game;
            gsmplayer::Record player;
            auto text=trial.TitleText();
            Call(0x405770,{0,P(&game)+0x84},{P(text),U(std::strlen(text))});
            Word(P(&player)+0x10)=trial.Index();
            Byte(P(&player)+0x28)=trial.Slot();
            Call(0xad54a0,{0,P(&game)},{manager,P(&player)});
        }
        Word(0x18f60b4)=trial.MissingSession()?0:manager;
        Word(0x18f60dc)=backdrop.Address();
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f60e3)=trial.DLC();
        Byte(0x18cae00)=trial.Dialog();
        Byte(0x18f71bd)=trial.Selector();
        Byte(0x18f6de8)=trial.Exclusions();
        Byte(0x18f253c)=Byte(0x18f253d)=0;
        setup[1]=trial.Maps()?P(maps):0;
        setup[2]=trial.Maps()?P(maps+2):0;
        scene.Reset(false,trial.Active());
        for (U j=0;j<Count;++j) {
            items[j].Flag(0x78)=trial.Visible(j);
            if (trial.Has(j)) scene.Add(items[j]);
        }
        for (auto& text:labels) text="initial";
        rings.Flag(0x78)=1;
        Word(self)=scene.Address();
        Byte(self+0x99)=1;
        Byte(self+0xc4)=trial.Changed();
    }
    void Activate(bool yes) {
        if (yes) Call(0xc6f290,{},{U(trial.Mode()),U(trial.Extra())});
        else Call(0xc6f230,{0,0,0,0,self});
        Check(!vm.Top());
    }
    void Dump() {
        U mask=0;
        for (U i=0;i<Count;++i) if (items[i].Flag(0x78)) mask|=1u<<i;
        Status(mask,Byte(self+0x9a),scene.Visible(),Byte(0x18f253c),Byte(0x18f253d),rings.Flag(0x78),
               Word(self+0x54),Word(self+0x58),Word(self+0xbc),
               Byte(self+0x50)+2*Byte(self+0x70)+4*Byte(self+0x71),labels);
    }
    void Stop() {
        Check(!vm.Run(trial.Verify().c_str()));
        Call(0xc6db60);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
};
} // namespace skirmishflow
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1066560);
    Call(0x108d820);
    return skirmishflow::Run<skirmishflow::Original>(argc,argv);
}
