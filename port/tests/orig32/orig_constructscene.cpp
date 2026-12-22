#include "frontend_scene.h"
#include "../constructscene_fixture.h"
#include <cstring>

namespace constructscene {
using frontend32::Byte;
using frontend32::Word;
constexpr U owner=0x18f37f8;
static frontend32::Scene* panel;
static U __stdcall Open(const char* alias,const char* name) {
    Header(alias,name);
    return panel->Address();
}
static void __stdcall Remove(const char* name) { Close(name); }
static void __fastcall Drop(U,const char* name) { Unbind(name); }
static void __cdecl Hide(U scene) { Check(scene==panel->Address());std::printf(" hide"); }
static void Register(const char* name,U address) {
    constexpr U methods[]{0xbda810,0xbda950,0xbdb610,0xbdb5a0,0xbda9b0,0xbdae30,0xbdb3c0,
                          0xbdb680,0xbdba80,0xbdbde0,0xbdbea0,0xbdbf10,0xbdbf80};
    for (unsigned i=0;i<13;++i)
        if (methods[i]==address) { Bind(name,i);return; }
    Check(false);
}
extern "C" __attribute__((used)) void __cdecl ConstructionTexture(U item,U texture) {
    Texture(Word(item+0x50),texture-0x100);
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl %edi;pushl 8(%esp);call _ConstructionTexture;addl $8,%esp;ret $4");
}
static void Redirect() {
    bvser32::Redirect();
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Open));
    HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
    HookJump(0xb27110,reinterpret_cast<void*>(frontend32::Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(Drop));
    HookJump(0xb1f380,reinterpret_cast<void*>(Image));
    frontend32::registration=Register;
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
}

struct Original {
    Trial trial;
    frontend32::Scene scene;
    frontend32::Control controls[Count];
    U defs[2][39]{},children[15]{};
    explicit Original(Trial t):trial(t) {
        panel=&scene;
        scene.Reset(t.Visible(),t.Active());
        for (unsigned i=0;i<Count;++i) {
            auto& c=controls[i];
            c.Init(Name(i).c_str());
            c.Flag(0x78)=t.Shown(i);
            c.data[0x50/4]=i;
            if (i==26 || i==27) {
                c.Flag(0x95)=1;
                c.Flag(0x9d)=t.Enabled(i);
                c.data[0x98/4]=t.State(i);
                c.data[0x48/4]=c.data[0x7c/4]=P(defs[i-26]);
                for (unsigned k=0;k<8;++k) defs[i-26][28+k]=0x100+k;
            }
            if (i>=52) {
                auto& p=controls[Parent(i)];
                children[i-52]=c.Address();
                p.data[10]=P(&children[i-52]);
                p.data[11]=p.data[10]+4;
            }
            if (t.Present(i)) scene.Add(c);
        }
    }
    unsigned Id(U p) { return p?Word(p+0x50):~0u; }
    void Run() {
        std::memset(reinterpret_cast<void*>(owner),0,0xb0);
        std::memset(reinterpret_cast<void*>(owner+0x28),0xff,0x50);
        Byte(0x18ca540)=trial.Pad();
        Call(0x10907e0);
        Check(!Word(owner) && !Word(owner+0x10) && !Word(owner+0x14) &&
              !Word(owner+0x20) && !Word(owner+0x24) && Word(owner+0x78)==1);
        for (unsigned i=0;i<20;++i) Check(!Word(owner+0x28+4*i));
        auto nil=Word(owner+0x80);
        Check(nil && Byte(nil+0x39) && Word(nil)==nil && Word(nil+4)==nil && Word(nil+8)==nil);
        Check(!Word(owner+0x84) && !Word(owner+0xac));
        U target[1]{owner+0x14},other[2]{P(target),owner+0x14};
        Word(owner+0x14)=P(target);
        if (trial.n&2) target[0]=P(other);
        Call(0xbd0410);
        Check(Word(owner)==scene.Address() && !Byte(owner+5));
        auto& folder=*reinterpret_cast<stats32::Text*>(owner+0x90);
        std::printf(" %u %u %s %u %u",scene.Visible(),scene.Active(),folder.c_str(),
                    Id(Word(owner+0x24)),Id(Word(owner+0xac)));
        for (unsigned i=0;i<20;++i) std::printf(" %u",Id(Word(owner+0x28+4*i)));
        for (unsigned i=0;i<Count;++i) Element(i,controls[i].Flag(0x78),controls[i].Flag(0x95));
        Call(0xbd09f0);
        Check(!Word(owner) && !Word(owner+0x24) && !Word(owner+0x10) && !Word(owner+0x84));
        Call(0x10bfc60);
        Check(!Word(owner+0x80) && !Word(owner+0x84));
        Check((trial.n&2)?target[0]==P(other) && !other[1]:!target[0]);
    }
};
} // namespace constructscene

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    constructscene::Redirect();
    return constructscene::Run<constructscene::Original>(argc,argv);
}
