#include "frontend_scene.h"
#include "../frontlaunch_fixture.h"
#include <windows.h>

namespace frontlaunch {
using frontend32::Byte;
using frontend32::Word;
constexpr U slot=0x18f60b4,active=0x18f60b0,current=0x18f2088;
static U base;
static U __cdecl StartTicks() { return P(&base); }
static U __stdcall Player(stats32::Text* name) { stats32::Init(*name,Name());return P(name); }
static U __thiscall Exit(U self,U reason,U immediate) {
    Check(self==0x18f2060 && !reason && immediate);
    EndSession();
    return 1;
}
static void __stdcall Close(U mode) { Check(!mode); }
static void __cdecl Reset() { Word(current)=0; }
static void __thiscall Activate(U self,U show) { Check(self==0x18f6ae8);Main(show); }
static void Select(U target) { Check(!target);Focus(); }
extern "C" __attribute__((used)) U __cdecl StartFrontend(U manager,U flags) {
    Check(manager==Word(slot) && flags==U(Prepared()));
    if (Reject()) return 0;
    Word(current)=manager;
    return 1;
}
static __attribute__((naked)) void Launch() {
    asm volatile("pushl 4(%esp);pushl %esi;call _StartFrontend;addl $8,%esp;ret $4");
}
static unsigned Count(U actor) {
    U pair[4]{};
    Check(Call(0xad5170,{0,actor},{P(pair+1),13})==P(pair+1));
    unsigned count=pair[3];
    for (U p=Word(pair[2]);p!=pair[2];p=Word(p)) Check(Word(p+8)==0xca7520);
    Call(0xad5050,{P(pair)});
    return count;
}
static U Owned(const char* value) {
    U ptr=0;
    Call(0xb92960,{0,0,0,0,0,P(&ptr)},{P(value)});
    return ptr;
}
static const char* Text(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
struct Original {
    unsigned char provider[0x360]{};
    Original() {
        Word(0x18f207c)=P(provider);
        provider[0x359]=Platform();
        Word(0x18f2084)=0xad53c0;
        Word(slot)=Word(current)=Word(0x18f206c)=Word(0x18f2070)=0;
        Byte(active)=1;
        Byte(0x18ca540)=Controller();
        Byte(0x18f77c5)=Byte(0x18f785c)=0;
    }
    ~Original() {
        if (Word(slot)) Call(0xc4b160);
        Word(0x18f207c)=0;
        Check(!Word(slot) && !Word(current));
    }
    void Start() {
        U existing=Existing()?Call(0xad53c0):0;
        U result=Prepared()?Call(0xc4b5d0,{0,0,0,0,0,existing},{Owned(Id()),Owned(Scenario())})
                           :Call(0xc4b710,{},{Owned(Id()),Owned(Scenario()),existing});
        U actor=Word(slot);
        Check(bool(result&255)==!Reject() && actor==Word(current));
        if (actor && !Existing()) {
            U g=actor+24;
            Check(Word(g+32)==1);
            U p=Word(Word(g+28))+16;
            Dump(Text(g+0x84),Text(g+0x48),Text(g+0x64),Word(g+0x44)&65535,Byte(g+0x24),
                 Word(g+0xbc),int(Word(g+0xd4)),Byte(g+0xdd),Text(p+0x40),
                 Word(p+0x10),Byte(p+0x2a),Byte(p+0x2d));
        }
        State(result&255,Byte(active),actor,Word(0x18f2070),actor?Count(actor):0u);
        if (Detach()) Word(current)=0;
    }
    void Event() {
        if (U actor=Word(slot)) Call(0xad7fe0,{0,actor});
        Flags(Byte(0x18f77c5),Byte(0x18f785c));
        Byte(0x18f785c)=0;
    }
};
static void Redirect() {
    frontend32::focus=Select;
    HookJump(0xc4ae70,reinterpret_cast<void*>(Player));
    HookJump(0xb81660,reinterpret_cast<void*>(StartTicks));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xaf0080,reinterpret_cast<void*>(Exit));
    HookJump(0xad5610,reinterpret_cast<void*>(Launch));
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xc59130,reinterpret_cast<void*>(Activate));
    HookJump(0xaea910,reinterpret_cast<void*>(Close));
    HookJump(0xaea9c0,reinterpret_cast<void*>(Reset));
}
} // namespace frontlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    frontlaunch::Redirect();
    return frontlaunch::Run<frontlaunch::Original>(argc,argv);
}
