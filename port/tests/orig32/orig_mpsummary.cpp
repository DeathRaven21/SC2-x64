#include "frontend_scene.h"
#include "../mpsummary_fixture.h"

namespace mpsummary {
using frontend32::Byte;
using frontend32::Word;
using frontend32::Scene;
using frontend32::Control;
using Text=stats32::Text;
constexpr U owner=0x18f76f8;
constexpr U handlers[]{0xcabeb0,0xcabf30,0xcabf90,0xcac020,0xcac090,0xcac190,0xcac2c0,0xcac110};
static U release;
static Scene *screen,*replay;
static Trial t;
static int __cdecl RegisterExit(U entry) { release=entry;return 0; }
static U __stdcall Load(const char* name,const char* file) {
    mainmenu::Load(name,file);
    return screen->Address();
}
static void __cdecl Hide(U p) { Check(p==screen->Address());mainmenu::Transition(false); }
static void Bind(const char* name,U action) {
    for (U j=0;j<std::size(handlers);++j) if (handlers[j]==action) { mainmenu::Add(name,j);return; }
    Check(false);
}
static void __fastcall SendBack(U,U p) {
    Check(p==(t.Replay()?replay->Address():0));
    Raise(p!=0);
}
static void __stdcall Change(U p,const Text* value,U a,U b) {
    Check(!a && !b);
    auto& key=*reinterpret_cast<Text*>(p+0x58);
    Label(key.c_str(),std::string(value->c_str(),value->size));
}
static void __cdecl PublishSummary() { Publish(); }
extern "C" __attribute__((used)) U __cdecl ReadSummaryRating(U player,U result) {
    Check(player==Word(0x18f207c));
    Report();
    if (!t.Available()) return 0;
    auto scores=t.Scores();
    std::memcpy(reinterpret_cast<void*>(result),scores.data(),16);
    Byte(result+16)=t.Won();
    Byte(result+17)=t.Disconnected();
    return 1;
}
static __attribute__((naked)) void Rating() {
    __asm__ volatile("pushl %edi;pushl %esi;call _ReadSummaryRating;addl $8,%esp;ret");
}
static void Prepare() {
    frontend32::Prepare();
    frontend32::registration=Bind;
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb26e50,reinterpret_cast<void*>(SendBack));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Change));
    HookJump(0xca7580,reinterpret_cast<void*>(PublishSummary));
    HookJump(0xb05130,reinterpret_cast<void*>(Rating));
    Word(0x18ca66c)=reinterpret_cast<U>(Hide);
}
static void Walk(U node,U head) {
    if (node==head) return;
    Walk(Word(node),head);
    Key(reinterpret_cast<Text*>(node+12)->c_str(),Word(node+40));
    Walk(Word(node+8),head);
}
struct Original {
    Scene scene,other;
    Control widgets[Count];
    explicit Original(Trial trial) {
        t=trial;
        screen=&scene;
        replay=&other;
        scene.Reset(t.Visible(),t.Active());
        for (int j=0;j<Count;++j) {
            auto& e=widgets[j];
            e.Init(names[j]);
            e.Flag(0x78)=t.Shown(j);
            scene.Add(e);
        }
        Byte(0x18ca540)=t.Controller();
        Word(0x18f207c)=P(this);
        Word(0x18f7344)=t.Replay()?replay->Address():0;
        std::memset(reinterpret_cast<void*>(owner),0,0x1f0);
        release=0;
        Call(0x1094dd0);
        Check(release==0x10c0f60 && !Call(0xca5650));
        Check(!Word(owner) && !Word(owner+4+20) && !Byte(owner+0x20) && !Word(owner+0x24));
        Check(Word(owner+0x60)==~0u && Word(owner+0x64)==0xbf800000);
        Start(reinterpret_cast<Text*>(0x18f77f4)->c_str(),int(Word(owner+0x68)),
              Word(owner+0x78)+Word(owner+0x84)+Word(owner+0x90)+Word(0x18f77f0));
    }
    ~Original() {
        Call(release);
        for (U off:{0x70u,0x7cu,0x88u,0xd8u,0xe4u,0xf0u,0x1dcu})
            Check(!Word(owner+off+4) && !Word(owner+off+8));
        Word(0x18f207c)=Word(0x18f7344)=0;
    }
    void EraseRow() {
        // Only the mapped value is destroyed. The owning tree retains the node storage.
        U node[0xa8/4]{};
        U p=P(node)+16,key=node[3]=0x12340000+t.i;
        node[0]=1;node[1]=2;node[2]=3;node[0xa4/4]=0x41234567;
        Call(0xca5120,{},{p});
        U total=0;
        constexpr U fields[]{4,0x28,0x44};
        for (U j=0;j<3;++j) {
            auto text=DetailKey(t.i,j,3);
            stats32::Init(*reinterpret_cast<Text*>(p+fields[j]),text.c_str());
            U table=p+0x70+12*j;
            for (U k=0;k<(t.i+j)%6;++k) {
                Text name{};
                stats32::Init(name,DetailKey(t.i,j,k).c_str());
                Word(Call(0x513ee0,{0,P(&name)},{table}))=0x3f800000;
                stats32::Take(name);
            }
            total+=Word(table+8);
        }
        Call(0xcb0f60,{},{P(node)});
        Check(node[0]==1 && node[1]==2 && node[2]==3 && node[3]==key && node[0xa4/4]==0x41234567);
        U remaining=0;
        for (U j=0;j<3;++j) {
            auto& text=*reinterpret_cast<Text*>(p+fields[j]);
            Check(!text.size && text.capacity==15 && !text.c_str()[0]);
            Check(!Word(p+0x74+12*j));
            remaining+=Word(p+0x78+12*j);
        }
        Erased(node[3],total,remaining);
    }
    void Initialize() {
        Call(0xca5b70);
        Check(Call(0xca5650)==scene.Address());
        for (int j=0;j<4;++j) Check(Word(0x18f7828+4*j)==widgets[j].Address());
        if (t.Controller()) {
            Check(Word(0x18f78e0)==widgets[Prompt].Address());
            for (U j=0;j<4;++j) {
                Word(0x18f7820)=j;
                Check(Call(0xcab580)==widgets[Player1+j].Address());
                Check(Word(0x18f7838+4*j)==widgets[Selected1+j].Address());
            }
        } else for (int j=0;j<8;++j) Check(Word(0x18f7860+4*j)==widgets[Left+j].Address());
        U head=Word(0x18f77ec);
        Walk(Word(head+4),head);
        Start(reinterpret_cast<Text*>(0x18f77f4)->c_str(),int(Word(0x18f77c8)),Word(0x18f77cc));
        State(scene.Visible(),Byte(0x18f77c4),Mask());
    }
    U Mask() {
        U bits=0;
        for (int j=0;j<Count;++j) bits|=U(widgets[j].Flag(0x78))<<j;
        return bits;
    }
    void Step(bool active,bool pending) {
        Byte(0x18f77c4)=active;
        Byte(0x18f785c)=pending;
        Byte(0x18f78e4)=t.LeftSide();
        Call(0xca68d0);
        State(Byte(0x18f77c4),Byte(0x18f785c),Mask());
    }
    void Shutdown() {
        Call(0xca5ef0);
        Check(!Call(0xca5650) && !Byte(0x18f77c4));
    }
};
} // namespace mpsummary
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    mpsummary::Prepare();
    return mpsummary::Run<mpsummary::Original>(argc,argv);
}
