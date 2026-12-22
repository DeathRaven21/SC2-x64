#include "frontend_scene.h"
#include "../optionsmenu_fixture.h"

namespace optionsmenu {
using frontend32::Byte;
using frontend32::Word;
using stats32::Text;
constexpr U self=0x18f6d10;
constexpr U handlers[]{0xc64b10,0xc64ba0,0xc64c30,0xc64cb0,0xc64f60,0xc64de0,0xc64e60,0xc64ee0,
    0xc64d40,0xc65970,0xc65aa0,0xc65dd0,0xc65e50,0xc65510,0xc65040,0xc65620,0xc656f0,0xc65760,
    0xc657d0,0xc65840,0xc658a0,0xc65bd0,0xc65c40,0xc65cf0};
static frontend32::Scene* panels;
static frontend32::Control* items;
static U world[0x564/4],table[15],manager,pointer[24];
static std::string label;
static int SceneIndex(U p) {
    if (!p) return -1;
    for (int j=0;j<SceneCount;++j) if (panels[j].Address()==p) return j;
    Check(false);
    return -1;
}
static int Id(U p) {
    if (!p) return -1;
    for (int j=0;j<Count;++j) if (items[j].Address()==p) return j;
    Check(false);
    return -1;
}
static U __stdcall Resolve(Text* text,const char* name,const char* suffix) {
    stats32::Init(*text,(std::string(name)+suffix).c_str());
    return P(text);
}
static U __stdcall Load(const char* alias,const char* name) { return panels[SceneId(alias,name)].Address(); }
static void __cdecl Show(U ptr) { Transition(SceneIndex(ptr),true); }
static void __cdecl Hide(U ptr) { Transition(SceneIndex(ptr),false); }
static void __fastcall Select(U p,U,U checked,U notify) {
    Check(checked==1);
    Byte(p+0x95)=1;
    Toggle(Id(p),notify);
}
static void __stdcall RadioSelect(U p) { RadioTab(Id(p)); }
static void __stdcall Label(U ptr,const Text* text,U a,U b) {
    Check(Id(ptr)==Tooltip && !a && !b);
    label.assign(text->c_str(),text->size);
}
static void __stdcall Read(U p) { Check(p==self);LoadValues(); }
static void __stdcall Update(U p) { Check(p==self);Display(); }
static void __stdcall Apply(U p,U a,U b) { Check(p==self);Save(a,b); }
static void __cdecl Repopulate() { Bindings(); }
static void __fastcall Main(U owner,U,U state) { Check(owner==0x18f6ae8);mainmenu::Service("main",state); }
static void __stdcall GameMenu(U state) { mainmenu::Service("game",state); }
static void __cdecl PauseWorld() { Pause(true); }
static void __cdecl ResumeWorld() { Pause(false); }
static void __fastcall Gestures(U) { HideGestures(); }
static U __fastcall Pointer(U p) { Check(p==P(&manager));return P(pointer); }
static void __fastcall Sound(U owner,U,const Text* value) { Check(owner==0x18f0c20);Back(value->c_str()); }
struct Original {
    frontend32::Scene scenes[SceneCount];
    frontend32::Control controls[Count];
    U def[24]{};
    Original() {
        panels=scenes;
        items=controls;
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::registration=[](const char* name,U f) {
            for (U j=0;j<24;++j) if (f==handlers[j]) { mainmenu::Add(name,j);return; }
            Check(false);
        };
        frontend32::focus=[](U p) { Focus(Id(p)); };
        frontend32::localize=Lookup;
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        table[7]=P(reinterpret_cast<void*>(Sound));
        table[14]=P(reinterpret_cast<void*>(Pointer));
        Word(0x18f0c20)=manager=P(table);
        Word(0x18ca5d0)=P(&manager);
        HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb1f4e0,reinterpret_cast<void*>(Select));
        HookJump(0xb1fbb0,reinterpret_cast<void*>(RadioSelect));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xc5ef90,reinterpret_cast<void*>(Read));
        HookJump(0xc615b0,reinterpret_cast<void*>(Update));
        HookJump(0xc61bf0,reinterpret_cast<void*>(Apply));
        HookJump(0xc638c0,reinterpret_cast<void*>(Repopulate));
        HookJump(0xc59130,reinterpret_cast<void*>(Main));
        HookJump(0xbe1d00,reinterpret_cast<void*>(GameMenu));
        HookJump(0xa89bf0,reinterpret_cast<void*>(PauseWorld));
        HookJump(0xa89ca0,reinterpret_cast<void*>(ResumeWorld));
        HookJump(0xc28290,reinterpret_cast<void*>(Gestures));
        for (int j=0;j<Count;++j) controls[j].Init(Name(j).c_str());
    }
    ~Original() {
        Word(0x18ca66c)=Word(0x18ca770)=Word(0x18f0c20)=Word(0x18ca5d0)=Word(0x18ca63c)=0;
    }
    void Start() {
        std::memset(reinterpret_cast<void*>(self),0,0x70);
        Check(Call(0xc5e2a0)==self);
        Byte(0x18ca540)=trial.Controller();
        Word(0x18ca63c)=trial.InGame()?P(world):0;
        Byte(P(world)+0x480)=trial.BlocksCancel();
        Byte(P(world)+0x4be)=trial.PauseBlocked();
        Byte(P(world)+0x560)=trial.GesturesHidden();
        Byte(0x18f3d14)=trial.BindingsBlocked();
        Byte(0x18f60b0)=trial.FrontendActive();
        Byte(0x18f6aec)=trial.MainActive();
        Byte(0x18f253c)=Byte(0x18f253d)=0;
        Byte(P(pointer)+0x5c)=1;
        Word(self+0x4c)=trial.LayoutIndex();
        def[23]=trial.TabIndex();
        label="initial";
        for (int j=0;j<SceneCount;++j) scenes[j].Reset(trial.Visible(j),trial.Active(j));
        for (int j=0;j<Count;++j) {
            auto& c=controls[j];
            c.data[18]=P(def);
            c.data[0x98/4]=0;
            c.Flag(0x78)=trial.Visible(j);
            c.Flag(0x95)=0;
            if (trial.Has(j)) scenes[Parent(j)].Add(c);
        }
    }
    void Initialize() {
        Call(0xc5e3c0,{},{self});
        U first=Word(self+0x54),n=(Word(self+0x58)-first)/12;
        Check(n==(trial.Controller()?0:12));
        for (U j=0;j<n*3;++j) {
            int k=FirstKey+j;
            Check(Word(first+j*4)==(trial.Has(k)?controls[k].Address():0));
        }
        if (!trial.Controller()) {
            U scroll=Word(self+0x60);
            Check(Id(scroll)==Scrollbar && Byte(scroll+0xc0));
            Check(Word(scroll+0xd4)==0xc64a50 && Word(scroll+0xd8)==0xc64a90 && Word(scroll+0xdc)==0xc64ae0);
        }
    }
    void Activate(bool state) { Call(0xc5ed90,{0,self},{U(state)}); }
    void ScrollListOpen() { Word(self+0x34)=controls[ScrollList].Address(); }
    bool Dispatch(int id,Input e) {
        U event[15]{e.type};
        event[6]=e.key;event[10]=e.axis;event[11]=U(e.x)&65535;
        event[12]=U(e.sampleX)&65535;event[14]=e.button;
        return frontend32::Dispatch(handlers[id],controls[Tab],event,trial.TooltipKey());
    }
    void Flags() {
        optionsmenu::Flags(Byte(self+0x48),Byte(self+0x6c),Byte(0x18f253c),Byte(0x18f253d),
            int(Word(self+0x4c)),SceneIndex(Word(self+4)),Id(Word(self+0x30)),Id(Word(self+0x34)),
            Id(Word(self+0x2c)),controls[Wheel].data[0x98/4],Byte(P(pointer)+0x5c),label.c_str());
    }
    bool Visible(int j) { return scenes[j].Visible(); }
    int Flags(int j) { return controls[j].Flag(0x78)+2*controls[j].Flag(0x95); }
    void Stop() {
        Call(0xc5ebf0);
        Check(!Byte(self+0x48) && !Byte(self+0x6c) && !Word(self) && !Word(self+0x18));
        Check(Word(self+0x54)==Word(self+0x58));
        Call(0xc5e350);
    }
};
} // namespace optionsmenu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return optionsmenu::Run<optionsmenu::Original>(argc,argv);
}
