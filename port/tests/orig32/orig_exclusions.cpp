#include "frontend_scene.h"
#include "blueprint.h"
#include "gsm_game.h"
#include "../exclusions_fixture.h"

namespace exclusions {
using frontend32::Byte;
using frontend32::Word;
using stats32::Text;
constexpr U self=0x18f6de8,game=self+0x18;
constexpr U actions[]{0xc6c410,0xc6c4a0,0xc6c510,0xc6c630,0xc6c580};
static frontend32::Scene* scene;
static frontend32::Control* items;
static U wrapper;
static int Id(U ptr) {
    if (!ptr) return -1;
    for (int j=0;j<Count;++j) if (ptr==items[j].Address()) return j;
    Check(false);
    return -1;
}
static U __cdecl Lua() { return wrapper; }
static U __cdecl Valid() { return 1; }
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene->Address();
}
static void __cdecl Show(U ptr) { Check(ptr==scene->Address());mainmenu::Transition(true); }
static void __cdecl Hide(U ptr) { Check(ptr==scene->Address());mainmenu::Transition(false); }
static U __fastcall GetHelp(U,U row,Text* result) {
    Help(row);
    stats32::Init(*result,"some unused option help");
    return P(result);
}
static Text& Caption(U p) { return *reinterpret_cast<Text*>(p+0x7c); }
static void __stdcall SetLabel(U ptr,const Text* value,U a,U b) {
    Check(!a && !b);
    stats32::Take(Caption(ptr));
    stats32::Init(Caption(ptr),value->c_str());
}
static void __stdcall Say(U ptr,Text title,Text line) {
    Check(ptr==0x18f7000);
    Announce(stats32::Take(title),stats32::Take(line));
}
static void Keys() {
    U end=Word(game+0xc8),it=Word(end);
    while (it!=end) {
        std::printf(" +%s",reinterpret_cast<Text*>(it+12)->c_str());
        Call(0x7a87f0,{0,0,P(&it)});
    }
}
static void __fastcall Send(U owner,U,U data,U index) {
    Check(owner==Word(0x18f60b4) && data==game && Word(game+0x20)==1);
    U node=Word(Word(game+0x1c));
    Submit(index,reinterpret_cast<Text*>(game+0x84)->c_str(),Byte(node+0x3d));
    Keys();
}
static void __stdcall RefreshOptions(U ptr) { Check(ptr==0x18f7000);Options(); }

struct Original {
    script32::State vm;
    frontend32::Scene panel;
    frontend32::Control controls[Count];
    U definition[Count][24]{},children[Count][9]{};
    Original() {
        wrapper=P(vm.wrapper);
        scene=&panel;
        items=controls;
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::registration=[](const char* key,U f) {
            for (U n=0;n<5;++n) if (actions[n]==f) { mainmenu::Add(key,n);return; }
            Check(false);
        };
        frontend32::focus=[](U ptr) { Word(0x18f252c)=ptr;Focus(Id(ptr)); };
        frontend32::refresh=[](U ptr) { Refresh(Id(ptr),Word(ptr+0x98)); };
        frontend32::localize=Lookup;
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
        HookJump(0xc77e20,reinterpret_cast<void*>(GetHelp));
        HookJump(0xc7c060,reinterpret_cast<void*>(Say));
        HookJump(0xad6760,reinterpret_cast<void*>(Send));
        HookJump(0xc77370,reinterpret_cast<void*>(RefreshOptions));
        for (int j=0;j<Count;++j) {
            auto& c=controls[j];
            c.Init(Name(j).c_str());
            auto* p=c.data;
            p[10]=p[11]=P(children[j]);p[12]=P(children[j]+9);
            p[18]=P(definition[j]);
            if (Parent(j)>=0) Call(0xb121f0,{0,0,0,0,0,P(p)},{controls[Parent(j)].Address()});
            if (j>=Selection && j<Key) {
                p[21]=7;
                p[2]=20;p[3]=220;p[4]=(j-Selection)*37;p[5]=p[4]+31;
            }
        }
        Check(!vm.Run(setup));
    }
    ~Original() {
        Word(0x18ca770)=Word(0x18ca66c)=Word(0x18f252c)=0;
    }
    void Start() {
        Check(!vm.Run(trial.Script().c_str()));
        Check(Call(0xc6a190)==self);
        Word(0x18f60b4)=Call(0xad53c0);
        if (trial.Host()) Update(false);
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f7050)=trial.MP();
        Word(0x18f252c)=controls[Prior].Address();
        panel.Reset(trial.Shown(),trial.Active());
        for (int j=0;j<Count;++j) {
            auto& c=controls[j];
            stats32::Init(Caption(c.Address()),"initial");
            c.Flag(0x78)=trial.Visible(j);
            c.data[0x98/4]=trial.Checked(j);
            definition[j][23]=trial.Index(j);
            if (trial.Has(j)) panel.Add(c);
        }
    }
    void Update(bool latest) {
        gsmgame::Record record;
        gsmplayer::Record player;
        for (U j=0;j<trial.Size();++j) if (trial.Include(j,latest)) gsmgame::Option(P(&record),Rule(j));
        auto* title=latest?"current":"original";
        Call(0x405770,{0,P(&record)+0x84},{P(title),U(std::strlen(title))});
        Word(P(&player)+0x10)=trial.Id();
        Call(0xad54a0,{0,P(&record)},{Word(0x18f60b4),P(&player)});
    }
    void Activate(bool yes) { Call(0xc6a390,{0,self},{U(yes)}); }
    bool Dispatch(int id,Input e,const char* arg) {
        U event[15]{e.type};
        event[10]=e.axis;
        event[11]=(U(e.x)&65535)|(U(e.y)<<16);
        event[12]=(U(e.sampleX)&65535)|(U(e.sampleY)<<16);
        event[14]=e.button;
        return frontend32::Dispatch(actions[id],controls[Group],event,arg);
    }
    void Flags() {
        Check(!vm.Top());
        exclusions::Flags(panel.Visible(),Byte(self),Byte(self+0x1d4),Id(Word(0x18f252c)),
                          Id(Word(self+8)),Id(Word(self+12)),Word(self+16),Word(self+0x1d0));
    }
    bool Visible(int j) { return controls[j].Flag(0x78); }
    bool Checked(int j) { return controls[j].data[0x98/4]; }
    const char* Label(int j) { return Caption(controls[j].Address()).c_str(); }
    void Rules() { Keys(); }
    void Stop() {
        Call(0xc6a210);
        for (auto& c:controls) stats32::Take(Caption(c.Address()));
        U manager=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
};
} // namespace exclusions
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1066560);
    Call(0x108d820);
    return exclusions::Run<exclusions::Original>(argc,argv);
}
