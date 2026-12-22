#include "frontend_scene.h"
#include "gsm_game.h"
#include "script_state.h"
#include "../browserrows_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace browserrows {
using frontend32::Word;
using frontend32::Byte;
constexpr U owner=0x18f6158;
static U wrapper;
extern "C" __attribute__((used)) U __cdecl BrowserMeasure(const char* text) {
    return floats::Bits(Measure(text));
}
__attribute__((naked)) static void Advance() {
    asm volatile("pushl 4(%esp);call _BrowserMeasure;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
static U __cdecl State() { return wrapper; }
static U __cdecl Exit(U fn) { Check(fn==0x10c0850 || fn==0x10c07f0 || fn==0x10c0820);return 0; }
static std::int64_t __cdecl Ticks() { return 0; }
static void __stdcall Image(const char*) {}

static void __thiscall Toggle(U p,bool value,bool notify) {
    Check(!value && notify);
    Byte(p+0x95)=value;
}
static void Assign(U field,const char* value) { Call(0x405770,{0,field},{P(value),U(std::strlen(value))}); }
struct Original {
    U player[0x52c/4]{},children[13][6]{};
    frontend32::Scene scene;
    frontend32::Control status,online,bar,controls[13][7],arrows[4];
    U font[12]{},definition[37]{};
    void LabelControl(frontend32::Control& c,U width) {
        U p=c.Address();
        Check(Call(0xb1aba0,{0,scene.Address(),0,0,0,P(definition)},{p,0})==p);
        Word(p+12)=width;
        ++font[1];
        Word(p+0xe4)=P(font);
    }
    void Release(frontend32::Control& c) {
        U p=c.Address();
        Call(Word(Word(p)),{0,p},{0});
        c.Name().capacity=15;
        c.Name().size=0;
    }
    static std::string Text(frontend32::Control& c) {
        auto& value=*reinterpret_cast<stats32::Text*>(c.Address()+0x7c);
        return {value.c_str(),value.size};
    }
    Original() {
        std::memset(reinterpret_cast<void*>(owner),0,0x2d4);
        Call(0x10931e0);
        Word(0x18f207c)=P(player);
        player[0x528/4]=Online();
        scene.Reset(true,true);
        font[1]=1;
        LabelControl(status,320);
        LabelControl(online,320);
        status.Init("label_status");
        scene.Add(status);
        Word(owner)=scene.Address();
        Word(owner+4)=bar.Address();
        Word(owner+0x270)=online.Address();
        Word(owner+0x268)=Selected();
        Word(owner+0x48)=Scroll();
        Word(owner+0x58)=Tab();
        Word(owner+0x294)=Column();
        for (U i=0;i<4;++i) Word(owner+0x29c+4*i)=arrows[i].Address();
        reftest::Text key;
        key.assign("known",5);
        Assign(Call(0x7632d0,{0,P(&key)},{0x18f6420}),"display name");
        for (U i=0;i<13;++i) {
            auto* c=controls[i];
            for (U j=0;j<7;++j) {
                U p=c[j].Address();
                Word(owner+0x68+0x28*i+4*j)=p;
                if (j>=2 && j<=5) LabelControl(c[j],j==2?Width(i):320);
                Byte(p+0x78)=1;
                if (j) children[i][j-1]=p;
            }
            c->Flag(0x95)=1;
            Word(c->Address()+0x28)=P(children[i]);
            Word(c->Address()+0x2c)=P(children[i]+6);
        }
    }
    ~Original() {
        Call(0x10c0850);
        Word(0x18f207c)=0;
        Release(status);
        Release(online);
        for (auto& row:controls)
            for (U j=2;j<=5;++j) Release(row[j]);
        Check(font[1]==1);
    }
    void Add(bool friends,U i) {
        gsmgame::Record record;
        U game=P(&record);
        Word(game+0x38)=i;
        Word(game+0x3c)=7;
        Assign(game+0x84,Title(i).c_str());
        Assign(game+0x48,Map(i));
        Assign(game+0xa0,Victory(i));
        Byte(game+0x25)=Players(i);
        Byte(game+0x17c)=Locked(i);
        Byte(game+0x19c)=Hidden(i);
        Call(friends?0xc4e6a0:0xc4e3b0,{0,game});
    }
    void Show() {
        Call(0xc4fee0,{},{owner});
        float bounds[4];
        std::memcpy(bounds,reinterpret_cast<void*>(bar.Address()+0xc4),16);
        Header(Word(owner+0x268),Word(owner+0x4c),Word(owner+0x50),online.Flag(0x78),
               Text(online),Text(status),bounds);
        for (U i=0;i<13;++i) {
            U row=owner+0x60+0x28*i,mask=0;
            for (U j=0;j<7;++j) if (controls[i][j].Flag(0x78)) mask|=1u<<j;
            Row(Word(row),Word(row+4),Word(row+0x24),mask,controls[i][0].Flag(0x95),
                Text(controls[i][2]),Text(controls[i][3]),Text(controls[i][4]),Text(controls[i][5]));
        }
    }
};
void Prepare() {
    frontend32::Prepare();
    frontend32::localize=Label;
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    Call(0x1090050);
    HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
    HookJump(0x42a660,reinterpret_cast<void*>(Advance));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(Toggle));
    HookJump(0xac1100,reinterpret_cast<void*>(State));
    Call(0x10931a0);
    Call(0x10931c0);
}
} // namespace browserrows
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    script32::State state;
    browserrows::wrapper=P(state.wrapper);
    browserrows::Check(state.Run(browserrows::lua,"@browser")==0);
    browserrows::Prepare();
    int result=browserrows::Run<browserrows::Original>(argc,argv);
    Call(0x10c0820);
    Call(0x10c07f0);
    return result;
}