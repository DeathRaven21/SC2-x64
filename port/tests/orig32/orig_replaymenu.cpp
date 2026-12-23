#include "frontend_scene.h"
#include "../replaymenu_fixture.h"

namespace replaymenu {
using frontend32::Byte;
using frontend32::Word;
using frontend32::Control;
using frontend32::Scene;
using Text=stats32::Text;
constexpr U menu=0x18f7344;
constexpr U handlers[]{0xc8bd90,0xc8be60,0xc8bf30,0xc8bfb0};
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
    for (U i=0;i<4;++i) if (handlers[i]==action) { mainmenu::Add(name,i);return; }
    Check(false);
}
static void __stdcall Label(U p,const Text* value,U a,U b) {
    Check(!a && !b);
    auto& key=*reinterpret_cast<Text*>(p+0x58);
    Action(key.c_str(),std::string(value->c_str(),value->size));
}
static void __thiscall Acquire(void*,U keys) { Check(keys==1);mainmenu::Service("edit",true); }
static void __thiscall Release(void*) { mainmenu::Service("edit",false); }
static void __stdcall Populate(U p) { Check(p==menu);std::printf(" populate"); }
static void __thiscall Save(Text* value) { Action("save",value->c_str()); }
static void __thiscall Read(Text* value) { Action("load",value->c_str()); }
static void __stdcall Erase(Text* value) { Action("delete",value->c_str()); }
static void __cdecl Pause() { mainmenu::Service("pause",true); }
static void __cdecl Resume() { mainmenu::Service("pause",false); }
static void __stdcall Fit(U) {}

static void Prepare() {
    frontend32::Prepare();
    frontend32::registration=Bind;
    frontend32::localize=Local;
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb16e90,reinterpret_cast<void*>(Fit));
    HookJump(0xa89bf0,reinterpret_cast<void*>(Pause));
    HookJump(0xa89ca0,reinterpret_cast<void*>(Resume));
    HookJump(0xc8af60,reinterpret_cast<void*>(Populate));
    HookJump(0xc8a1b0,reinterpret_cast<void*>(Save));
    HookJump(0xc8a8a0,reinterpret_cast<void*>(Read));
    HookJump(0xc8aca0,reinterpret_cast<void*>(Erase));
    Word(0x18ca770)=reinterpret_cast<U>(Show);
    Word(0x18ca66c)=reinterpret_cast<U>(Hide);
}

struct Original {
    Scene scene;
    Control widgets[6];
    Text items[3]{};
    U session[0x500/4]{},vt[11]{};
    Text& Edit() { return *reinterpret_cast<Text*>(widgets[4].Address()+0x80); }
    explicit Original(Trial t) {
        screen=&scene;
        scene.Reset(t.Visible(),t.Active());
        for (int i=0;i<6;++i) { widgets[i].Init(controls[i]);scene.Add(widgets[i]); }
        vt[9]=reinterpret_cast<U>(Acquire);
        vt[10]=reinterpret_cast<U>(Release);
        widgets[4].data[0]=P(vt);
        widgets[4].Flag(0x78)=t.Available();
        stats32::Init(Edit(),"test replay");
        for (int i=0;i<3;++i) stats32::Init(items[i],rows[i]);
        auto& list=widgets[5];
        list.data[0xc4/4]=P(items);
        list.data[0xc8/4]=P(items+3);
        list.data[0xd0/4]=~0u;
        Byte(0x18ca540)=t.Controller();
        Word(0x18ca63c)=t.i%3?P(session):0;
        Byte(P(session)+0x4be)=t.i%3==2;
        Call(0x1093e80);
        Check(release==0x10c0bd0 && Call(0xc89c80)==menu+8 && !Call(0xc89c50));
    }
    ~Original() {
        Call(release);
        Check(!Word(menu+0x1c) && Word(menu+0x20)==15);
        stats32::Take(Edit());
        for (auto& value:items) stats32::Take(value);
        Word(0x18ca63c)=0;
    }
    void Initialize() { Call(0xc89d60,{0,0,0,0,0,menu}); }
    void Open(int mode) {
        Call(0xc89c60,{U(mode)});
        Call(0xc89e70,{0,menu},{1});
    }
    void Pick(int row) { widgets[5].data[0xd0/4]=U(row); }
    void Send(U action,U button) {
        U event[24]{};
        event[6]=button;
        Check(frontend32::Dispatch(handlers[action],widgets[5],event,"a long replay item payload"));
    }
    void Dump() {
        auto& edit=widgets[4];
        bool ready=Byte(menu+0x24);
        Check(Call(0xc89c50)==(ready?scene.Address():0));
        Check(!Word(Call(0xc89c80)+20));
        State(ready,scene.Visible(),edit.Flag(0x78),int(Call(0xc89c70,{menu})),
              Edit().c_str(),edit.data[0xf8/4],edit.data[0xfc/4]);
    }
    void Request(bool save) { Call(save?0xc8b590:0xc8b5c0); }
    void Close() { Call(0xc89e70,{0,menu},{0}); }
    void Shutdown() { Call(0xc89e20);Check(!Byte(menu+0x24)); }
};
} // namespace replaymenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    replaymenu::Prepare();
    return replaymenu::Run<replaymenu::Original>(argc,argv);
}
