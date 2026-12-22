#include "campaign_progress.h"
#include "../campaignflow_fixture.h"

namespace campaignflow {
using campaignmenu::Word;
using campaignmenu::Byte;
using campaignmenu::self;
using campaigndisplay::Node;
using stats32::Text;
inline bool current;
inline std::string title;
static U __cdecl SessionCurrent() { return current; }
static void __thiscall EndSession(U owner,U force) { Check(owner==Word(0x18f60b4) && force==1);Close(); }
static void __stdcall RefreshDifficulty(U owner) { Check(owner==self);Difficulty(); }
static void __cdecl Shown(U address) {
    const int id=address==P(campaignmenu::screens[0].scene)?0:1;
    Check(address==P(campaignmenu::screens[id].scene));
    Show(id);
}
extern "C" __attribute__((used)) void __cdecl FocusCampaign(U p) {
    if (p==0x18f6020) Focus("default");
    else Focus(p?reinterpret_cast<Text*>(p+0x58)->c_str():nullptr);
}
static __attribute__((naked)) void SetFocusControl() {
    asm volatile("pushl %esi;call _FocusCampaign;addl $4,%esp;ret");
}
static void __stdcall Title(Node* e,Text* value,U a,U b) {
    Check(!std::strcmp(e->Name().c_str(),names[0]) && !a && !b);
    title=value->c_str();
}
static void __stdcall SetLogo(const char* path) { Logo(path); }
static U __cdecl Manager() { return 1; }
static U __stdcall Cue(U manager,const char* path,U) { Check(manager==1);Sound(path);return 0; }

inline U Pending(U task) {
    U state=Word(task);
    Check(state && !Word(task+4) && !Word(state+0x48));
    Check(!std::strcmp(reinterpret_cast<Text*>(state+8)->c_str(),"Preload Movies"));
    Check(Word(state+0x28)==0x15702f8 && Word(state+0x30)==0xc2c5e0);
    return state;
}
extern "C" __attribute__((used)) void __cdecl QueueCampaign(U task) {
    Check(task==Word(0x18f5a4c));
    Pending(task);
    Queued();
}
static __attribute__((naked)) void Queue() {
    asm volatile("pushl %esi;call _QueueCampaign;addl $4,%esp;ret");
}
// All jobs stay pending. The callback stores a plain function pointer,
// and no thread, timer or synchronization handle is created by this probe.
static void __stdcall Drop(U task) {
    U state=Pending(task);
    stats32::Take(*reinterpret_cast<Text*>(state+8));
    Call(0xbbc8a0,{},{state});
    Word(task)=0;
}
struct Original : campaignprogress::Original {
    Node extra[5];
    U vt[3]{},manager=P(vt);
    Original() {
        namespace d=campaigndisplay;
        d::game=&vm;d::prefs[0]=P(d::prefvt);
        d::prefvt[16]=P(reinterpret_cast<void*>(d::Read));
        d::prefvt[4]=P(reinterpret_cast<void*>(d::Integer));
        d::current=1;
        vt[2]=P(reinterpret_cast<void*>(EndSession));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        HookJump(0xaca9b0,reinterpret_cast<void*>(d::Preferences));
        HookJump(0xaea870,reinterpret_cast<void*>(SessionCurrent));
        HookJump(0xc4c7e0,reinterpret_cast<void*>(Reset));
        HookJump(0xc30d10,reinterpret_cast<void*>(RefreshDifficulty));
        HookJump(0xc2db20,reinterpret_cast<void*>(Launch));
        HookJump(0xb28320,reinterpret_cast<void*>(SetFocusControl));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Title));
        HookJump(0xb17f00,reinterpret_cast<void*>(SetLogo));
        HookJump(0x50fd20,reinterpret_cast<void*>(Manager));
        HookJump(0x511c40,reinterpret_cast<void*>(Cue));
        HookJump(0x414f20,reinterpret_cast<void*>(Queue));
        HookJump(0x414d50,reinterpret_cast<void*>(Drop));
        for (int j=0;j<5;++j) stats32::Init(extra[j].Name(),names[j]);
        Check(!vm.Run(setup));
    }
    ~Original() { Word(0x18ca770)=Word(0x18f60b4)=Word(0x18f60dc)=0; }
    void Test(Case t) {
        Check(!vm.Run(t.Script().c_str()));
        for (int j=0;j<2;++j) panels[j].Configure(t,j);
        for (int j=0;j<5;++j) {
            panels[j<2].Add(nodes[j].data);
            Byte(P(nodes+j)+0x95)=0;
            if (t.Has(j)) panels[0].Add(extra[j].data);
            Byte(P(extra+j)+0x78)=1;
        }
        Word(0x18ca540)=t.Controller();
        Word(0x18f60dc)=P(panels[0].scene);
        Word(0x18f60b4)=t.Session()?P(&manager):0;
        current=t.Current() && t.Session();
        Byte(0x18f60e3)=t.Reset();
        Byte(0x18f253c)=1;Byte(0x18f253d)=0;
        Byte(0x18cad49)=0;
        Byte(self+0x79)=bool(t.i&4);
        Call(0x405770,{0,self+8},{P(""),0});
        Call(0x405770,{0,self+0x24},{P(""),0});
        title.clear();
        auto inspect=[&] {
            State(reinterpret_cast<Text*>(self+8)->c_str(),title.c_str(),Byte(P(panels[0].scene)+0x24),
                  Byte(P(panels[1].scene)+0x24),t.Has(3) && Byte(P(extra+3)+0x78),Byte(self+0x79),
                  t.Has(4) && Byte(P(extra+4)+0x78),Word(0x18f5a4c)!=0,Byte(0x18f253c),
                  Byte(0x18f253d),Word(0x18f60b4)!=0);
        };
        if (t.i&2) { Check((Call(0xc2e200)&255)==1);inspect(); }
        Call(0xc2bf40,{},{1});inspect();
        Text faction{};
        stats32::Init(faction,t.Faction());
        Call(0xc2c710,{},{self,P(&faction)});inspect();
        stats32::Take(faction);
        Check((Call(0xc2e200)&255)==1);inspect();
        Call(0xc2bf40,{},{0});inspect();
        Stop();
        Check(!Word(0x18f5a4c));
    }
};
} // namespace campaignflow

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaignflow::Run<campaignflow::Original>(argc,argv);
}