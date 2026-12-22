#include "ingamechat_scene.h"
#include "script_state.h"
#include "console.h"

namespace ingamechat {
static U cleanup,handlers[3]{},vmOwner,player[0xa4/4]{};
static bool focused;
static int __cdecl ExitHandler(U fn) { cleanup=fn;return 0; }
static void __cdecl Discard(const char*,...) {}
static U __cdecl StatePtr() { return vmOwner; }
static U __stdcall Resolve(Str* value,const char* name,const char* suffix) {
    Check(!*suffix);stats32::Init(*value,name);return P(value);
}
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"chat") && !std::strcmp(name,"ingame_chat"));return P(scene);
}
static void __stdcall Remove(const char* alias) { Check(!std::strcmp(alias,"chat")); }
extern "C" __attribute__((used)) void __cdecl BindChat(const char* name,U fn) {
    constexpr U functions[]{0xbc2520,0xbc2660,0xbc26e0};
    for (U i=0;i<3;++i) if (fn==functions[i]) {
        Check(!handlers[i] && !std::strcmp(name,actions[i]));handlers[i]=fn;return;
    }
    Check(false);
}
static __attribute__((naked)) void Bind() {
    asm volatile("pushl 4(%esp);pushl %edi;call _BindChat;addl $8,%esp;ret $4");
}
static void __fastcall Unbind(U,const char* name) {
    for (U i=0;i<3;++i) if (!std::strcmp(name,actions[i])) { handlers[i]=0;return; }
    Check(false);
}
static U __fastcall GetColor(const char* name) { return Color(name); }
extern "C" __attribute__((used)) U __cdecl ChatTooltip(const char* group,const char* key,Str* out) {
    Check(!std::strcmp(group,"chat_menu"));
    stats32::Init(*out,Text(key));return P(out);
}
static __attribute__((naked)) void Translate() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _ChatTooltip;addl $12,%esp;ret $4");
}
static void __thiscall Acquire(U node,U yes) { Check(node==Node(5) && yes==1);focused=true; }
static void __thiscall Release(U node) { Check(node==Node(5));focused=false; }
static void __thiscall Bottom(U node) { Check(node==Node(6)); }
static void __thiscall Clear(U node) { Call(0x405770,{0,node+0x80},{P(""),0}); }
static void __fastcall Select(U checked) { Byte(Node(0)+0x84)=checked&255; }
static U __cdecl Local() { return P(player); }
static void __stdcall Send(const char** message,U channel) { Sent(channel,*message); }

struct Original : ChatScene {
    script32::State vm;
    U world[0x568/4]{},vt[16]{};
    Original() {
        Check(!vm.Run(script));
        vmOwner=P(vm.wrapper);
        nodes[5][0]=P(vt);
        vt[0x24/4]=P(reinterpret_cast<void*>(Acquire));
        vt[0x28/4]=P(reinterpret_cast<void*>(Release));
        HookJump(0xac1100,reinterpret_cast<void*>(StatePtr));
        HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
        HookJump(0xb27110,reinterpret_cast<void*>(Bind));
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        HookJump(0xb27c40,reinterpret_cast<void*>(GetColor));
        HookJump(0xb27a70,reinterpret_cast<void*>(Translate));
        HookJump(0xb1c280,reinterpret_cast<void*>(Bottom));
        HookJump(0xb15bd0,reinterpret_cast<void*>(Clear));
        HookJump(0xb10ed0,reinterpret_cast<void*>(Select));
        HookJump(0xad81d0,reinterpret_cast<void*>(Local));
        HookJump(0xaec880,reinterpret_cast<void*>(Send));
    }
    void Init(Trial t) {
        Prepare(t);
        focused=false;
        Byte(Node(0)+0x84)=0;
        stats32::Init(String(Node(5)+0x80),"");
        Word(Node(2)+0xe8)=~U(0);
        Byte(0x18ca540)=t.Pad();
        Word(0x18ca63c)=t.World()?P(world):0;
        Byte(P(world)+0x4be)=t.AllowsToggle();
        Byte(P(world)+0x560)=t.Hidden();
        Word(P(world)+0x564)=P(player);
        Byte(P(player)+0x2b)=t.Observer();
        stats32::Init(String(P(player)+0x40),t.Player().c_str());
        Call(0x10905e0);Check(cleanup==0x10bfbc0);
        Check(!Call(0xbc12e0) && !(Call(0xbc12f0)&255) && Byte(self+5)==1 && Word(self+0x14)==0xbf800000);
        Call(0x1090600);Check(cleanup==0x10bfbd0);
        Call(0x1090630);Check(cleanup==0x10bfbe0);
        for (const char* name:commands) {
            auto* cmd=console32::FindCommand(name);Check(cmd);
            Registration(cmd->name,cmd->help);
        }
        Call(0xbc1440);
        for (auto handler:handlers) Check(bool(handler)!=t.Pad());
        if (!t.Pad()) Check(Word(self+0xc)==Node(0) && Word(self+8)==Node(1));
        std::printf(" team[%s]",String(self+0x34).c_str());
    }
    void State() {
        Check(Call(0xbc12e0)==P(scene));
        Attached(Call(0xbc12f0)&255,Byte(P(scene)+0x24),Byte(Node(3)+0x78),Byte(Node(4)+0x78),
                 focused,Byte(Node(0)+0x84),Byte(self+5),Word(self+0x10),Word(Node(2)+0xe8),
                 Label(2).c_str(),String(Node(5)+0x80).c_str());
    }
    void Command(bool show) { console32::ExecuteCommand(commands[show?0:1]); }
    void Toggle(bool a,bool b,bool c) { Call(0xbc1cc0,{},{a,b,c}); }
    void Checkbox(bool checked) { Byte(Node(0)+0x84)=checked; }
    void Content(const std::string& text) {
        Call(0x405770,{0,Node(5)+0x80},{P(text.c_str()),U(text.size())});
    }
    void Dispatch(int which,int kind,int key) {
        U ev[15]{U(kind)};
        ev[6]=key;
        Str arg{};
        stats32::Init(arg,which?"":"unused long callback argument");
        U p[7]{};
        std::memcpy(p,&arg,sizeof p);
        Check(Call(handlers[which],{},{Node(5),P(ev),p[0],p[1],p[2],p[3],p[4],p[5],p[6]})&255);
    }
    void History() { std::printf(" history{%s}",Label(6).c_str()); }
    void Finish() {
        Call(0xbc1630);
        for (auto handler:handlers) Check(!handler);
        Check(!Call(0xbc12e0) && Word(self+0x14)==0xbf800000);
        Call(0x10bfbe0);
        Call(0x10bfbd0);
        for (const char* name:commands) Check(!console32::FindCommand(name));
        Call(0x10bfbc0);
        for (U p:{self+0x18,self+0x34}) Check(!String(p).size && String(p).capacity==15);
        stats32::Take(String(Node(5)+0x80));
        stats32::Take(String(P(player)+0x40));
        Cleanup();
    }
};
} // namespace ingamechat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    console32::PrepareOutput();
    HookJump(0xefdfec,reinterpret_cast<void*>(ingamechat::ExitHandler));
    Call(0x417a30);
    Call(0x420030);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(ingamechat::Discard));
    int result=ingamechat::Run<ingamechat::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
