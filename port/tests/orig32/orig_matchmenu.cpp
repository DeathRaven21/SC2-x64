#include "frontend_scene.h"
#include "../matchmenu_fixture.h"

namespace matchmenu {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f5cc0;
U scene,cleanup;
std::string labels[count];
int Index(U item) { return item?int(Word(item+0x50)):-1; }
int __cdecl Exit(U fn) { Check(fn==0x10c0790);cleanup=fn;return 0; }
U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene;
}
void __cdecl Show(U p) {
    Check(p==scene && Byte(p+0x24) && Byte(p+0x25));
    mainmenu::Transition(true);
}
void __cdecl HideScene(U p) {
    Check(p==scene && !Byte(p+0x24) && Byte(p+0x25));
    mainmenu::Transition(false);
}
void __stdcall Listen(U fn) { Check(fn==0xc46780);Frame(true); }
void __stdcall Ignore(U fn) { Check(fn==0xc46780);Frame(false); }
void __stdcall SetLabel(U ptr,const Text* text,U a,U b) {
    auto i=Index(ptr);
    Check(i>=0 && U(i)<count && !a && !b);
    labels[i].assign(text->c_str(),text->size);
}
U __fastcall Send(U ptr,U,U* event) { return Event(Index(ptr),event[0]); }
void __stdcall Scan(U p) { Check(p==self); }
extern "C" __attribute__((used)) void __cdecl MatchTexture(U item,U texture) {
    Texture(Index(item),texture-0x100);
}
static __attribute__((naked)) void Refresh() {
    asm volatile("pushl %edi;pushl 8(%esp);call _MatchTexture;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) U __cdecl MatchOptionKey(Text* out,const char* fmt,U i) {
    Check(!std::strcmp(fmt,"help%d") && i<3);
    stats32::Init(*out,("help"+std::to_string(i)).c_str());
    return P(out);
}
static __attribute__((naked)) void Format() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %esi;call _MatchOptionKey;addl $12,%esp;ret");
}
struct Original {
    frontend32::Scene panel;
    frontend32::Control items[count];
    U defs[count][39]{},children[3][5]{};
    Original() {
        std::memset(reinterpret_cast<void*>(self),0,0x31c);
        Call(0x1092f50);
        Check(cleanup==0x10c0790 && !Byte(self+0x314) && Word(self+0x318)==1);
        for (U i=0;i<5;++i) Check(!Word(self+0x2b8+16*i));
        scene=panel.Address();
        panel.Reset(trial.Shown(count),trial.Active());
        for (U i=0;i<count;++i) {
            auto& item=items[i];
            item.Init(names[i]);
            U p=item.Address();
            Word(p+0x50)=i;
            Word(p+0x48)=Word(p+0x7c)=P(defs[i]);
            defs[i][23]=trial.Index(i);
            Byte(p+0x78)=trial.Shown(i);
            panel.Add(item);
            labels[i].clear();
        }
        for (U i=0;i<3;++i) {
            auto group=items[groups[i]].Address();
            Word(group+0x54)=5;
            Word(group+0x28)=P(children[i]);
            Word(group+0x2c)=P(children[i]+size[i]);
            Word(group+0x80)=U(trial.Initial(i));
            for (U j=0;j<size[i];++j) {
                U id=groups[i]+1+j;
                auto p=items[id].Address();
                Word(p+0x54)=9;
                Word(p+0x40)=group;
                Byte(p+0x9d)=1;
                Byte(p+0x95)=trial.SelectedFlag(id);
                children[i][j]=p;
                defs[id][23]=j;
                for (U k=0;k<8;++k) defs[id][28+k]=0x100+k;
            }
        }
        labels[status]="waiting";
        Byte(0x18ca540)=trial.Controller();
        Byte(self+0x219)=trial.Ranked();
        Word(0x18f252c)=Word(0x18f253c)=0;
    }
    ~Original() {
        Call(cleanup);
        Word(0x18f252c)=scene=cleanup=0;
    }
    void Initialize() { Call(0xc453e0,{0,0,0,0,self}); }
    void Start() {
        Word(0x18f252c)=trial.Prior()?items[prior].Address():0;
        Byte(self)=1;
        for (U i=0;i<3;++i) Word(items[groups[i]].Address()+0x80)=U(trial.Selected(i));
        Call(0xc46c30,{0,self},{1});
    }
    void Cycle(bool forward) { Call(0xc46f90,{},{self,U(forward)}); }
    void Player(U i) { Call(0xc46f00,{0,0,0,0,0,self},{items[i].Address()}); }
    void Hide() { Call(0xc471c0,{self}); }
    bool Input(U id,int type) {
        U event[15]{U(type)};
        return frontend32::Dispatch(id?0xc47270:0xc47210,items[prior],event,
                                    trial.n&1?"heap allocated menu argument":"tiny");
    }
    void Stop() { Call(0xc46c30,{0,self},{0}); }
    void Shutdown() { Call(0xc45a10); }
    void Rows() {
        Check(Word(self+0x298)==4 && Word(self+0x2a4)==4 && Word(self+0x2b0)==4);
        for (U i=0;i<4;++i) {
            U k=i+1;
            auto a=Call(0xc47530,{self+0x290,P(&k)});
            auto b=Call(0xc47630,{self+0x29c,P(&k)});
            auto c=Call(0xc476d0,{0,P(&i),0,0,0,self+0x2a8});
            Row(i,Index(Word(a)),Index(Word(b)),reinterpret_cast<Text*>(c)->c_str());
        }
    }
    void Report() {
        Summary(Byte(self+0x314),Byte(self+0x315),panel.Visible(),Byte(self),
                Byte(0x18f253c),Byte(0x18f253d),int(Word(self+0x1d8)),int(Word(self+0x318)),
                Index(Word(0x18f252c)),Index(Word(self+0x200)));
        for (auto& item:items) std::printf("%d",item.Flag(0x78));
        for (U i=0;i<3;++i) {
            std::printf(" %d:",int(Word(items[groups[i]].Address()+0x80)));
            for (U j=0;j<size[i];++j) std::printf("%d",items[groups[i]+1+j].Flag(0x95));
        }
        for (U i:{title,status,help}) Label(labels[i]);
    }
};

void Prepare() {
    bvser32::Redirect();
    frontend32::registration=[](const char* name,U fn) {
        Check(fn==0xc47210 || fn==0xc47270);
        mainmenu::Add(name,fn==0xc47270);
    };
    frontend32::localize=Localize;
    Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
    Word(0x18ca66c)=P(reinterpret_cast<void*>(HideScene));
    HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(frontend32::Remove));
    HookJump(0xb27110,reinterpret_cast<void*>(frontend32::Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(frontend32::Drop));
    HookJump(0xb27530,reinterpret_cast<void*>(Listen));
    HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb11c10,reinterpret_cast<void*>(Send));
    HookJump(0xb1f380,reinterpret_cast<void*>(Refresh));
    HookJump(0xb80640,reinterpret_cast<void*>(Format));
    HookJump(0xc45e00,reinterpret_cast<void*>(Scan));
}
} // namespace matchmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    matchmenu::Prepare();
    return matchmenu::Run<matchmenu::Original>(argc,argv);
}