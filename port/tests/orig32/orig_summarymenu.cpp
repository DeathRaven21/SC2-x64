#include "bvser.h"
#include "script_state.h"
#include "statvalues.h"
#include "../summarymenu_fixture.h"

namespace summarymenu {
using bvser32::Word;
using stats32::Text;
constexpr U self=0x18f32d8;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static Trial trial{};
static U scene[24]{},item[3][56]{},nodes[3]{},handlers[7]{},joystick[32]{},input[32]{};
static bool requested;
static U cleanup;
static int __cdecl ExitHandler(U fn) { cleanup=fn;return 0; }
static U __stdcall Resolve(Text* s,const char* name,const char* suffix) {
    Check(!*suffix); stats32::Init(*s,name); return P(s);
}
static U __stdcall Load(const char* alias,const char* name) {
    Loaded(alias,name);return P(scene);
}
static void __stdcall Remove(const char* alias) { Removed(alias); }
extern "C" __attribute__((used)) void __cdecl BindSummary(const char* name,U fn) {
    constexpr U functions[]{0xbc0c50,0xbc0d40,0xbc0de0,0xbc0e70,0xbc1090,0xbc0ef0,0xbc0fb0};
    for (U i=0;i<7;++i) if (fn==functions[i]) {
        Check(!handlers[i] && !std::strcmp(name,names[i]));handlers[i]=fn;return;
    }
    Check(false);
}
static __attribute__((naked)) void Bind() {
    asm volatile("pushl 4(%esp);pushl %edi;call _BindSummary;addl $8,%esp;ret $4");
}
static void __fastcall Unbind(U,const char* name) {
    for (U i=0;i<7;++i) if (!std::strcmp(name,names[i])) {
        Check(handlers[i]);handlers[i]=0;return;
    }
    Check(false);
}
static void __cdecl Hide(U p) { Check(p==P(scene));std::printf(" hide"); }
static void __cdecl Show(U p) { Check(p==P(scene));std::printf(" show"); }
static void __cdecl Before() { std::printf(" before"); }
static void __thiscall Prompt(U) { std::printf(" prompt"); }
static void __thiscall Capture(U,U yes) { Check(yes==1);std::printf(" capture"); }
static void __cdecl Save() { std::printf(" save"); }
static void __thiscall After(U) { std::printf(" after"); }
static void __cdecl Profile() { std::printf(" profile"); }
static void __cdecl Refresh() { std::printf(" refresh"); }
static void __cdecl Objectives() { Draw(int(Word(self+4))); }
static void __cdecl Focus() { std::printf(" focus"); }
static U __stdcall Next(Text* value) {
    std::printf(" next");
    Call(0x405770,{0,P(value)},{P(nextMap),U(std::strlen(nextMap))});
    return trial.Next();
}
static void __stdcall Launch(Text* value) {
    Check(!std::strcmp(value->c_str(),nextMap));std::printf(" launch");
}
static void __fastcall Exit(U owner,U,U reason,U immediate) {
    Check(owner==0x18f2060 && reason==7 && !immediate); requested=true;
}
static U __thiscall Input(U) { return P(input); }
static U __cdecl Joystick() { return P(joystick); }
static void __stdcall Motors(U speed) { Check(!speed);std::printf(" stop"); }
static void __cdecl Pause() { std::printf(" pause"); }

struct Original {
    script32::State vm;
    U session[0x568/4]{},vt[32]{},object[1]{},prefs[32]{},goals[16]{};
    Original() {
        scene[2]=P(nodes);scene[3]=scene[4]=P(nodes+3);
        for (U j=0;j<3;++j) {
            nodes[j]=P(item[j]);
            stats32::Init(*reinterpret_cast<Text*>(nodes[j]+0x58),elements[j]);
        }
        object[0]=prefs[0]=P(vt);
        vt[1]=P(reinterpret_cast<void*>(Prompt));
        vt[0x38/4]=P(reinterpret_cast<void*>(Input));
        vt[0x50/4]=P(reinterpret_cast<void*>(After));
        vt[0x7c/4]=P(reinterpret_cast<void*>(Capture));
        Word(0x18ca5d0)=P(object);
        Word(0x18ca63c)=P(session);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(summarymenu::Show));
        session[0x564/4]=P(object);
        HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
        HookJump(0xb27110,reinterpret_cast<void*>(Bind));
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        HookJump(0xbe0490,reinterpret_cast<void*>(Before));
        HookJump(0xacaa50,reinterpret_cast<void*>(Save));
        HookJump(0xbbd070,reinterpret_cast<void*>(Profile));
        HookJump(0xbbd5b0,reinterpret_cast<void*>(Refresh));
        HookJump(0xbbf3e0,reinterpret_cast<void*>(Objectives));
        HookJump(0xb28320,reinterpret_cast<void*>(Focus));
        HookJump(0xbbf990,reinterpret_cast<void*>(Next));
        HookJump(0xbc08a0,reinterpret_cast<void*>(Launch));
        HookJump(0xaf0080,reinterpret_cast<void*>(Exit));
        HookJump(0x9a31b0,reinterpret_cast<void*>(Joystick));
        HookJump(0x9a3ac0,reinterpret_cast<void*>(Motors));
        HookJump(0xa89bf0,reinterpret_cast<void*>(Pause));
        HookJump(0xefdfec,reinterpret_cast<void*>(ExitHandler));
        Call(0x1066560);
        U old=Word(0x1528298),cmd=Call(0x1090500);
        Check(cmd==0x18f32b4 && Word(0x1528298)==cmd && Word(cmd+16)==old);
        Check(!std::strcmp(reinterpret_cast<const char*>(Word(cmd+4)),command));
        Check(!std::strcmp(reinterpret_cast<const char*>(Word(cmd+12)),help));
        Check(Word(cmd+20)==0xbc1130 && !Word(cmd+24));
        Check(!std::strcmp(reinterpret_cast<const char*>(Word(cmd+8)),"<global>"));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(!vm.Top());
    }
    ~Original() {
        for (U p:nodes) stats32::Take(*reinterpret_cast<Text*>(p+0x58));
    }
    void Start(Trial t) {
        trial=t;
        requested=false;
        Word(0x18f0698)=t.Prompt()?P(object):0;
        Word(0x18f1c90)=t.Profile()?P(prefs):0;
        prefs[0x34/4]=t.Saved()?6:0;
        Byte(0x18ca540)=t.Pad();
        Word(0x18ca630)=t.Phase();
        Byte(0x18ca5e6)=0;
        session[0x38/4]=t.Restart();
        Byte(P(session)+0x4be)=t.Paused();
        Byte(P(scene)+0x24)=t.Visible();
        Byte(P(scene)+0x25)=t.Active();
        Byte(P(input)+0x5c)=1;
        Call(0xbc1280,{0});
        Word(0x18f4260)=P(goals);
        Word(0x18f4264)=P(goals+t.Count());
        joystick[0x60/4]=0;
        for (U p:nodes) Byte(p+0x78)=1;
        if (t.i&1) { cleanup=0;Call(0x10904e0);Check(cleanup==0x10bfb90); }
        else Check(Call(0xbbcb40)==self);
        Check(!Word(self) && !Word(self+4) &&
              Word(self+0x38)==2 && !Byte(self+0x3c) && !Byte(self+0x3d));
        Word(self+4)=32;
        Call(0xbbcc90);
        Check(!Word(self+4) && !Byte(P(scene)+0x24) && Word(self)==P(scene));
        for (U j=0;j<7;++j) Check(bool(handlers[j])==((j>=5)==t.Pad()));
        Call(0x405770,{0,self+8},{P(nextMap),U(std::strlen(nextMap))});
        Word(self+4)=t.Scroll();
    }
    void Status() {
        State(Byte(self+0x3c),Byte(P(scene)+0x24),Byte(nodes[1]+0x78),Byte(nodes[2]+0x78),
              Byte(0x18f253c),Byte(P(input)+0x5c));
    }
    void Show(Trial t) {
        if (t.i%4==1) Check(!vm.Run("assert(UIShowCampaignSummary(123)==123)"));
        else if (t.i%4==3) Check(!vm.Run("UIShowCampaignSummary()"));
        else Call(t.i&2?0xbc11b0:0xbc0c40);
        Check(!vm.Top());
        Check(!t.Pad() || joystick[0x60/4]==0x40000000);
        Status();
    }
    void Event(Trial t,U which,U j) {
        U ev[15]{t.Type(j)};
        ev[6]=t.Key(j);
        ev[12]=U(std::uint16_t(t.Sample(j)))<<16;
        ev[14]=t.Button(j);
        Text arg{};
        stats32::Init(arg,j%2?"":"long unused action argument");
        U p[7]{};
        std::memcpy(p,&arg,sizeof p);
        auto result=Call(handlers[which],{},{nodes[2],P(ev),p[0],p[1],p[2],p[3],p[4],p[5],p[6]})&255;
        Result(result,int(Word(0x18ca630)),Byte(0x18ca5e6),requested,int(Word(self+4)));
        Status();
    }
    void Stop(Trial t) {
        Call(0xbbce20,{},{0}); Status();
        Call(0xbbcdc0);
        for (auto handler:handlers) Check(!handler);
        Check(!Word(self+0x1c));
        Call(t.i&1?cleanup:0xbbcbd0);
        Check(Word(self+0x20)==15 && !Word(self+0x1c));
    }
};
} // namespace summarymenu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return summarymenu::Run<summarymenu::Original>(argc,argv);
}
