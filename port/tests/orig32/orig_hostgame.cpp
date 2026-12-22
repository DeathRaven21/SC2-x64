#include "frontend_scene.h"
#include "../hostgame_fixture.h"

namespace hostgame {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6b38,focus=0x18c98a8;
constexpr U handlers[]{0xc5bf70,0xc5bff0,0xc5c070,0xc5c1b0,0xc5c250,0xc5c2c0};
static frontend32::Scene* scene;
static frontend32::Control* controls;
static U profile[0x360/4]{};
static Text& Field(Item id) { return *reinterpret_cast<Text*>(controls[id].Address()+0x80); }
static const char* Name(U p) { return reinterpret_cast<Text*>(p+0x58)->c_str(); }
static void ShowArgs(const char* label,U p) {
    Check(p==self+0x34 && !Byte(p+0x56) && !Byte(p+0x57) && !Word(p+0x58));
    auto* args=reinterpret_cast<Text*>(p);
    Args(label,args[0].c_str(),args[1].c_str(),args[2].c_str(),Byte(p+0x54)+2*Byte(p+0x55));
}
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene->Address();
}
static void __cdecl Shown(U ptr) { Check(ptr==scene->Address());mainmenu::Transition(true); }
static void __cdecl Hidden(U ptr) { Check(ptr==scene->Address());mainmenu::Transition(false); }
static void __stdcall Listen(U cb) { Check(cb==0xc5b8b0);Service("frame",true); }
static void __stdcall Ignore(U cb) { Check(cb==0xc5b8b0);Service("frame",false); }
static void __fastcall Main(U p,U,U yes) { Check(p==0x18f6ae8);Service("main",yes); }
static U __fastcall User(U* out) {
    const char* name=trial.User();
    auto size=U(std::strlen(name)+1);
    *out=Call(0xefe00e,{},{size});
    std::memcpy(reinterpret_cast<void*>(*out),name,size);
    return P(out);
}
static void __fastcall Acquire(U p,U,U yes) {
    Check(yes==1);
    Keyboard("get",Name(p));
    Word(focus)=p;
}
static void __fastcall Release(U p) {
    Keyboard("drop",Name(p));
    if (Word(focus)==p) Word(focus)=0;
}
static void __cdecl Select() { std::printf(" select"); }
static void __stdcall Changed(U value) { Check(!value); }
static U __fastcall Event(U sender,U,U* event) {
    Check(event[2]==0xbf800000 && event[3]==0xbf800000 && !event[6] && event[14]==14);
    CheckEvent(Name(sender),Byte(sender+0x84),event[0]);
    return 0;
}
static void __cdecl RefreshToggle() { std::printf(" toggle"); }
static U __cdecl Catalog() { return P(profile); }
static void __stdcall Setup(U owner,U yes,U dlc) { Check(owner==P(profile) && yes==1);Service("setup",dlc); }
static U __stdcall Open(U settings,U mode) {
    Check(mode==2);
    ShowArgs("open",settings);
    return trial.Open();
}
static void __stdcall Dialog(const char* msg,const char* button,U cb,U a,U b,U c,U d,U e,U f,U pause) {
    Check((!cb || cb==0xc4c540) && !a && !b && !c && !d && !e && !f && pause);
    Prompt(msg,button,cb!=0);
}
static void __stdcall Close(U yes) { Check(!yes);std::printf(" close"); }
static U __cdecl Valid() { return 1; }
static void __fastcall StartHost(U owner,U,U value,U cb) {
    Check(owner==P(profile) && !value && cb==0xc4c4a0);
    std::printf(" start");
}
static U __cdecl Session() { return P(profile); }
static void __fastcall Abort(U owner) { Check(owner==P(profile));std::printf(" cancel"); }
static void __fastcall Skirmish(U owner,U,U yes,U mode,U extra,U settings) {
    Check(owner==0x18f7000 && yes && mode==2 && !extra);
    ShowArgs("skirmish",settings);
}
static void __stdcall Guard(U ptr) { Check(Word(ptr)==0x18f60a0 && !Byte(ptr+4)); }
struct Original {
    frontend32::Scene panel;
    frontend32::Control items[Count];
    U vt[11]{};
    Original() {
        scene=&panel;
        controls=items;
        frontend32::Prepare();
        frontend32::localize=Lookup;
        frontend32::registration=[](const char* name,U f) {
            for (U i=0;i<6;++i) if (f==handlers[i]) { mainmenu::Add(name,i);return; }
            Check(false);
        };
        frontend32::refresh=[](U p) {
            Check(p==controls[Submit].Address());
            Service("submit",Byte(p+0x9d));
        };
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        Word(0x18f207c)=Word(0x18f60b4)=P(profile);
        vt[9]=P(reinterpret_cast<void*>(Acquire));
        vt[10]=P(reinterpret_cast<void*>(Release));
        for (U j=0;j<Count;++j) {
            items[j].Init(names[j]);
            items[j].data[0]=P(vt);
            items[j].data[0x54/4]=j>=Title && j<=Description?13:9;
        }
        for (Item id:{Title,Key,Description}) stats32::Init(Field(id),"");
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb27530,reinterpret_cast<void*>(Listen));
        HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
        HookJump(0xc59130,reinterpret_cast<void*>(Main));
        HookJump(0xb02e40,reinterpret_cast<void*>(User));
        HookJump(0xb15d50,reinterpret_cast<void*>(Select));
        HookJump(0xb16e90,reinterpret_cast<void*>(Changed));
        HookJump(0xb11c10,reinterpret_cast<void*>(Event));
        HookJump(0xb10f60,reinterpret_cast<void*>(RefreshToggle));
        HookJump(0xaff250,reinterpret_cast<void*>(Catalog));
        HookJump(0xac1c80,reinterpret_cast<void*>(Setup));
        HookJump(0xc4bff0,reinterpret_cast<void*>(Open));
        HookJump(0xc88080,reinterpret_cast<void*>(Dialog));
        HookJump(0xc87f20,reinterpret_cast<void*>(Close));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xad4eb0,reinterpret_cast<void*>(StartHost));
        HookJump(0xc4b130,reinterpret_cast<void*>(Session));
        HookJump(0xad6280,reinterpret_cast<void*>(Abort));
        HookJump(0xc6f300,reinterpret_cast<void*>(Skirmish));
        HookJump(0x41b1f0,reinterpret_cast<void*>(Guard));
    }
    ~Original() {
        for (Item id:{Title,Key,Description}) stats32::Take(Field(id));
        Word(0x18ca66c)=Word(0x18ca770)=Word(0x18f207c)=Word(0x18f60b4)=Word(focus)=0;
    }
    void Set(Item id,const char* value) {
        stats32::Take(Field(id));
        stats32::Init(Field(id),value);
    }
    void Start() {
        Word(focus)=0;
        Word(0x18f609c)=trial.Result();
        Byte(0x18f60e3)=trial.DLC();
        Byte(0x18ca540)=trial.Controller();
        Byte(P(profile)+0x359)=trial.Ready();
        scene->Reset(trial.Visible(),trial.Active());
        for (auto& item:items) scene->Add(item);
        items[Submit].Flag(0x9d)=trial.Enabled();
        items[Lock].Flag(0x84)=items[Private].Flag(0x84)=1;
        items[LockMark].Flag(0x78)=items[PrivateMark].Flag(0x78)=1;
        for (Item id:{Title,Key,Description}) Set(id,"old");
        Check(Call(0xc5b260)==self);
        if (trial.i&1) Call(0xc5b300,{0,0,0,0,0,self});
    }
    void EditValues() {
        Set(Title,trial.Name());
        Set(Key,trial.Value());
        Set(Description,trial.About());
        items[Lock].Flag(0x84)=trial.Marked();
        items[Submit].Flag(0x9d)=trial.Enabled();
    }
    void Request() { Call(0xc5bc60,{},{self}); }
    void Activate(bool yes) { Call(0xc5b680,{0,self},{U(yes)}); }
    void Update() { Call(0xc5b8b0); }
    bool Dispatch(Action action,Item source,U code) {
        U event[15]{};
        event[6]=code;
        event[8]=trial.Modifiers();
        return frontend32::Dispatch(handlers[action],items[source],event,trial.Arg());
    }
    void Dump() {
        auto mask=items[Submit].Flag(0x9d)+2*items[Lock].Flag(0x84)+4*items[LockMark].Flag(0x78)+
                  8*items[Private].Flag(0x84)+16*items[PrivateMark].Flag(0x78);
        Status(Byte(self+0x32),Byte(self+0x31),Byte(self+0x30),scene->Visible(),mask,Word(0x18f609c));
        Args("fields",Field(Title).c_str(),Field(Key).c_str(),Field(Description).c_str(),0);
        ShowArgs("settings",self+0x34);
    }
    void Stop() { Call(0xc5bc20);Check(!Word(self) && !Byte(self+0x32));Call(0xc5b2c0); }
};
} // namespace hostgame
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hostgame::Run<hostgame::Original>(argc,argv);
}
