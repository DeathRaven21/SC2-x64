#include "frontend_scene.h"
#include "../saveloadmenu_fixture.h"

namespace saveloadmenu {
using frontend32::Byte;
using frontend32::Word;
using frontend32::Control;
using frontend32::Scene;
using Text=stats32::Text;
constexpr U menu=0x18f73b0;
constexpr U handlers[]{0xc90850,0xc90920,0xc909f0,0xc90a70,0xc90b50,0xc90c90};
static U release;
static Scene* screen;
static int __cdecl RegisterExit(U entry) { release=entry;return 0; }
static U __stdcall Load(const char* name,const char* file) {
    mainmenu::Load(name,file);
    return screen->Address();
}
static void __cdecl Show(U p) { Check(p==screen->Address());mainmenu::Transition(true); }
static void __cdecl Hide(U p) { Check(p==screen->Address());mainmenu::Transition(false); }
static void Bind(const char* name,U action) {
    for (U i=0;i<6;++i) if (handlers[i]==action) { mainmenu::Add(name,i);return; }
    Check(false);
}
static void __stdcall Label(U p,const Text* value,U a,U b) {
    Check(!a && !b);
    auto& key=*reinterpret_cast<Text*>(p+0x58);
    Action(key.c_str(),std::string(value->c_str(),value->size));
}
static void __thiscall Acquire(void*,U keys) { Check(keys==1);mainmenu::Service("edit",true); }
static void __thiscall Release(void*) { mainmenu::Service("edit",false); }
static void __stdcall Fill(U p) { Check(p==menu);Populate(); }
static void __cdecl Pause() { mainmenu::Service("pause",true); }
static void __cdecl Resume() { mainmenu::Service("pause",false); }
static void __fastcall Raise(U,U p) { Check(p==screen->Address());Raised(); }
static Control* controlsBase;
static int Find(U p) {
    if (!p) return -1;
    for (int j=0;j<Count;++j) if (controlsBase[j].Address()==p) return j;
    Check(false);
    return -1;
}
static void Select(U p) {
    Focus(Find(p));
    Word(0x18f252c)=p;
}
static void Prepare() {
    frontend32::Prepare();
    frontend32::registration=Bind;
    frontend32::localize=Local;
    frontend32::focus=Select;
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb26e50,reinterpret_cast<void*>(Raise));
    HookJump(0xa89c80,reinterpret_cast<void*>(Pause));
    HookJump(0xa89d30,reinterpret_cast<void*>(Resume));
    HookJump(0xc8e200,reinterpret_cast<void*>(Fill));
    Word(0x18ca770)=reinterpret_cast<U>(Show);
    Word(0x18ca66c)=reinterpret_cast<U>(Hide);
}

struct Original {
    Scene scene;
    Control widgets[Count];
    U session[0x500/4]{},vt[11]{};
    explicit Original(Trial t) {
        controlsBase=widgets;
        screen=&scene;
        scene.Reset(t.Visible(),t.Active());
        for (int j=0;j<Count;++j) {
            widgets[j].Init(controls[j]);
            widgets[j].Flag(0x78)=bool(t.i&(1u<<(j%10)));
            if (j!=Context || t.Available()) scene.Add(widgets[j]);
        }
        vt[9]=reinterpret_cast<U>(Acquire);
        vt[10]=reinterpret_cast<U>(Release);
        widgets[Edit].data[0]=P(vt);
        Byte(0x18ca540)=t.Controller();
        Word(0x18ca63c)=t.i%3?P(session):0;
        Byte(P(session)+0x4be)=t.i%3==2;
        Word(0x18f252c)=t.i%5?widgets[Old].Address():0;
        Byte(0x18f253c)=bool(t.i&128);
        Byte(0x18f60b0)=bool(t.i&256);
        std::memset(reinterpret_cast<void*>(menu),0,0x54);
        Call(0x1093fc0);
        Check(release==0x10c0c00 && Call(0xc8c380)==menu+0x34 && !Call(0xc8c370));
    }
    ~Original() {
        stats32::Init(*reinterpret_cast<Text*>(menu+8),"a pending saved game on disk");
        stats32::Init(*reinterpret_cast<Text*>(menu+0x34),"a second string with heap storage");
        Call(release);
        Check(!Word(menu+0x1c) && Word(menu+0x20)==15 && !Word(menu+0x48) && Word(menu+0x4c)==15);
        Word(0x18ca63c)=Word(0x18f252c)=0;
    }
    void Initialize() { Call(0xc8c4c0); }
    void SetFirst(int first) { Call(0xc8c340,{U(first)}); }
    void Show(bool value) { Call(0xc8c6b0,{0,menu},{U(value)}); }
    void Open(bool load,bool story) { Call(load?0xc8f410:0xc8f3f0,{U(story)}); }
    void Reset() { Call(0xc8f3d0); }
    void ResetList() { Call(0xc90600); }
    void Dump() {
        Check(Call(0xc8c370)==scene.Address() && !Word(Call(0xc8c380)+20));
        U flags=0;
        for (int j=0;j<Count;++j) if (widgets[j].Flag(0x78)) flags|=1u<<j;
        State(Byte(menu+0x51),Byte(menu+0x50),scene.Visible(),Byte(0x18f253c),int(Word(menu+4)),
              Byte(menu+0x52),int(Call(0xc8c350)),int(Call(0xc8c360)),Find(Call(0xc8c330)),flags);
    }
    void Shutdown() { Call(0xc8c640);Check(!Byte(menu+0x51) && !Call(0xc8c350) && !Call(0xc8c360)); }
};
} // namespace saveloadmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    saveloadmenu::Prepare();
    return saveloadmenu::Run<saveloadmenu::Original>(argc,argv);
}
