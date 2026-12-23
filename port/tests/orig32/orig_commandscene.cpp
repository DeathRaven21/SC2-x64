#include "frontend_scene.h"
#include "script_state.h"
#include "../commandscene_fixture.h"

namespace commandscene {
using frontend32::Byte;
using frontend32::Word;
using Text=stats32::Text;
static frontend32::Scene* pages;
static U cleanup;
static int __cdecl AtExit(U f) {
    Check(f==0x10bfc10 && !cleanup);
    cleanup=f;
    return 0;
}
static U __stdcall Open(const char* alias,const char* file) {
    Opened(alias,file);
    return pages[std::strcmp(alias,"ingame_commands")==0].Address();
}
static void __stdcall Remove(const char* alias) { Removed(alias); }
static void __fastcall Unregister(U,const char* key) { Drop(key); }
static void __cdecl Hide(U scene) {
    Check(scene==pages[0].Address() || scene==pages[1].Address());
    std::printf(" hide%u",unsigned(scene==pages[1].Address()));
}
static void Register(const char* name,U method) {
    constexpr U actions[]={0xbce530,0xbce600,0xbce7c0,0xbce890,0xbce6f0,0xbce960,0xbceb10,
                           0xbceeb0,0xbcf050,0xbcec10,0xbcecb0,0xbcea70,0xbced40,0xbcee30};
    for (unsigned i=0;i<14;++i)
        if (method==actions[i]) { Registered(name,i);return; }
    Check(false);
}
struct Original {
    script32::State vm;
    frontend32::Scene panels[2];
    frontend32::Control controls[N],children[4];
    U refs[4]{},view[128]{};
    Original() {
        pages=panels;
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        frontend32::registration=Register;
        for (int i=0;i<N;++i) {
            auto& c=controls[i];
            c.Init(Name(i).c_str());
            c.data[0x50/4]=i;
            if (i>=4 && i<8) {
                refs[i-4]=children[i-4].Address();
                c.data[10]=P(&refs[i-4]);
                c.data[11]=c.data[10]+4;
            }
        }
    }
    ~Original() {
        Word(0x18ca654)=Word(0x18ca63c)=0;
        std::free(reinterpret_cast<void*>(Word(0x18f2578)));
        Word(0x18f2578)=Word(0x18f257c)=Word(0x18f2580)=0;
    }
    void Test(Trial t) {
        Check(!vm.Run(t.Script().c_str()));
        for (int j=0;j<2;++j) panels[j].Reset(t.Visible(j),t.Active(j));
        for (int i=0;i<N;++i) {
            controls[i].Flag(0x78)=t.Shown(i);
            if (t.Present(i)) panels[0].Add(controls[i]);
        }
        for (auto& c:children) c.Flag(0x78)=1;
        constexpr U base=0x18f33d0;
        std::memset(reinterpret_cast<void*>(base),0,0x3a4);
        Byte(0x18ca540)=t.Pad();
        Word(0x18ca63c)=t.View()?P(view):0;
        Word(0x18ca648)=0;
        for (U p:{0x18f3550,0x18f3610}) std::memset(reinterpret_cast<void*>(p),0x5a,0xc0);
        std::memset(reinterpret_cast<void*>(0x18f3730),0x6d,64);
        Call(0x10906d0);
        Check(cleanup==0x10bfc10);
        Check(!Word(base) && !Word(base+4) && !Byte(base+8) && !Byte(0x18f3770) &&
              Word(0x18f3414)==0x80000000u);
        for (U v:{0x18f33ec,0x18f34f8,0x18f3508,0x18f3518})
            Check(!Word(v+4) && !Word(v+8) && !Word(v+12));
        for (U m:{0x18f33fc,0x18f3408}) {
            const U nil=Word(m+4);
            Check(nil && !Word(m+8) && Word(nil)==nil && Word(nil+4)==nil && Word(nil+8)==nil);
        }
        Check(!Word(0x18f3714));
        for (int i=0;i<8;++i) {
            auto d=0x18f3550+48*i;
            Check(!Word(d) && !Word(d+4) && !Word(d+8) && Word(d+12)==0x80000000u &&
                  !Word(d+36) && Word(d+40)==15 && !Word(d+44));
            Check(!Word(0x18f3418+28*i+20));
        }
        for (int i=0;i<16;++i) Check(!Word(0x18f3730+4*i));
        Call(0xbc2e50);
        Check(Word(base)==panels[0].Address() && Word(base+4)==(t.Pad()?panels[1].Address():0));
        Check(Word(0x18f3528) && bool(Word(0x18f353c))!=t.Pad());
        auto show=[](U p) { Control(Word(p)?Word(Word(p)+0x50):~0u); };
        for (int i=0;i<8;++i) show(i<4?0x18f33dc+4*i:0x18f36f4+4*(i-4));
        for (int i=0;i<8;++i) {
            auto d=0x18f3550+48*i;
            show(d);show(d+4);show(d+8);Control(Word(d+44));
            stats32::Init(*reinterpret_cast<Text*>(d+16),"owned_command_text_long_enough_to_allocate");
        }
        for (int i=0;i<6;++i) show(0x18f3718+4*i);
        for (int i=0;i<16;++i) show(0x18f3730+4*i);
        for (auto& c:controls) std::printf("%d",int(c.Flag(0x78)));
        for (auto& c:children) std::printf("%d",int(c.Flag(0x78)));
        std::printf(" %d%d%d",int(panels[0].Visible()),int(panels[1].Visible()),
                    int(Word(0x18ca648)==0xbce340));
        for (U p=Word(0x18f2578);p<Word(0x18f257c);p+=28)
            Prefetch(reinterpret_cast<Text*>(p)->c_str());
        for (U p=Word(0x18f2578);p<Word(0x18f257c);p+=28)
            stats32::Take(*reinterpret_cast<Text*>(p));
        Word(0x18f257c)=Word(0x18f2578);
        stats32::Init(*reinterpret_cast<Text*>(0x18f36d4),"another_active_command_identifier");
        Call(0xbc3b50);
        Check(!Word(base) && !Word(base+4));
        Call(cleanup);
        cleanup=0;
        Check(!Word(0x18f3528) && !Word(0x18f353c) && !vm.Run(t.Verify()) && !vm.Top());
    }
};
} // namespace commandscene

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefdfec,reinterpret_cast<void*>(commandscene::AtExit));
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(commandscene::Open));
    HookJump(0xb26c20,reinterpret_cast<void*>(commandscene::Remove));
    HookJump(0xb27110,reinterpret_cast<void*>(frontend32::Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(commandscene::Unregister));
    return commandscene::Run<commandscene::Original>(argc,argv);
}
