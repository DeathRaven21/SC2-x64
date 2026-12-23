#include "bvser.h"
#include "../replayhud_fixture.h"

namespace replayhud {
using bvser32::Word;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U events[4]{},view[0x500/4],panel[16]{};
static int speed=0;
static bool ending=false;
struct Control {
    U words[48]{};
    bool Visible() { return Byte(P(this)+0x78)!=0; }
    bool Enabled() { return Byte(P(this)+0x9d)!=0; }
};
static Control pause,play,plus,minus,exitButton,exitLit,clockText,speedText;
static std::string clockLabel,speedLabel;
static U __stdcall Find(U parent,const char* name) {
    Check(parent==P(panel));
    if (!std::strcmp(name,"b_play")) return P(&play);
    if (!std::strcmp(name,"b_pause")) return P(&pause);
    if (!std::strcmp(name,"b_speed_plus")) return P(&plus);
    if (!std::strcmp(name,"b_speed_minus")) return P(&minus);
    if (!std::strcmp(name,"b_end")) return P(&exitButton);
    if (!std::strcmp(name,"b_end_lit")) return P(&exitLit);
    if (!std::strcmp(name,"label_clock")) return P(&clockText);
    if (!std::strcmp(name,"label_speed_val")) return P(&speedText);
    std::abort();
}
static U __stdcall Scene(const char* group,const char* scene) {
    Check(!std::strcmp(group,"replay_controls") && !std::strcmp(scene,"hud_replay"));
    return P(panel);
}
static U __stdcall Name(U dst,const char* name,U) {
    Word(dst+20)=0;
    Word(dst+24)=15;
    Call(0x405770,{0,dst},{P(name),U(std::strlen(name))});
    return dst;
}
static void __stdcall Label(U target,U value,U,U) {
    auto ptr=Word(value+24)<16?value+4:Word(value+4);
    Check(target==P(&clockText) || target==P(&speedText));
    (target==P(&clockText)?clockLabel:speedLabel)
        .assign(reinterpret_cast<const char*>(ptr),Word(value+20));
}
static void __thiscall Visible(Control* e,U show,U) { Byte(P(e)+0x78)=show; }
static void __thiscall End(void*,U action,U value) {
    Check(action==7 && !value);
    ending=true;
}
static void __thiscall Request(void*,int level) { speed=level; }
static int __thiscall Speed(void*) { return speed; }
static U __thiscall Clients(void*) {
    static U slots[16]{},client=P(slots);
    slots[13]=P(reinterpret_cast<void*>(&Request));
    slots[15]=P(reinterpret_cast<void*>(&Speed));
    return P(&client);
}
extern "C" void ReplayBinding(const char* name,U address) {
    for (unsigned i=0;i<4;++i) if (!std::strcmp(name,buttons[i])) {
        events[i]=address;
        return;
    }
    std::abort();
}
static void __attribute__((naked)) Register() {
    asm("pushl 4(%esp); pushl %edi; call _ReplayBinding; addl $8,%esp; ret $4");
}
static void __attribute__((naked)) Ignore() { asm("ret"); }
static void __fastcall Unbind(U,const char* name) { std::printf("drop:%s ",name); }
static void __stdcall Remove(const char* name) { std::printf("remove:%s ",name); }
struct Original {
    Original() {
        bvser32::Redirect();
        static U slots[8]{},services=P(slots);
        slots[3]=P(reinterpret_cast<void*>(&Clients));
        slots[6]=slots[7]=P(reinterpret_cast<void*>(&Ignore));
        Word(0x18f0698)=P(&services);
        Word(0x18ca644)=0xbe0c20;
        Word(P(view)+8)=Word(P(view)+12)=P(view)+8;
        Word(0x18ca63c)=P(view);
        Byte(P(view)+0x4bc)=1;
        Word(0x18ca540)=0;
        HookJump(0xb27110,reinterpret_cast<void*>(&Register));
        HookJump(0xb27830,reinterpret_cast<void*>(&Name));
        HookJump(0xb26ad0,reinterpret_cast<void*>(&Scene));
        HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(&Label));
        HookJump(0xb121c0,reinterpret_cast<void*>(&Visible));
        HookJump(0xb10000,reinterpret_cast<void*>(&Ignore));
        HookJump(0xaf0080,reinterpret_cast<void*>(&End));
        HookJump(0xb27250,reinterpret_cast<void*>(&Unbind));
        HookJump(0xb26c20,reinterpret_cast<void*>(&Remove));
        Byte(P(&pause)+0x78)=1;
        Word(0x152b8ac)=0x7fffffffu;
        Call(0xbf7880);
        for (auto fn:events) Check(fn!=0);
    }
    void Set(int requested) {
        Call(0xa82cb0,{U(requested)});
        std::printf("s%d ",speed);
    }
    void Update(const Case& c,bool done) {
        Byte(P(view)+0x4c8)=done;
        Word(P(view)+0x474)=c.tick;
        std::memcpy(reinterpret_cast<char*>(view)+0x47c,&c.fraction,4);
        if (!done) {
            Byte(P(&exitButton)+0x78)=1;
            Byte(P(&exitLit)+0x78)=0;
            for (auto e:{&play,&pause,&plus,&minus}) Byte(P(e)+0x9d)=1;
        }
        Call(0xbf7a70);
        if (!done) std::printf("%s %s ",clockLabel.c_str(),speedLabel.c_str());
        else std::printf("finish %u %u %u %u %u %u %u %u %s %s %d ",
                         exitButton.Visible(),exitLit.Visible(),pause.Enabled(),plus.Enabled(),
                         minus.Enabled(),play.Enabled(),play.Visible(),pause.Visible(),
                         clockLabel.c_str(),speedLabel.c_str(),int(Word(0x152b8ac)));
    }
    void Click(unsigned i,U button) {
        ending=false;
        U event[12]{};
        event[6]=button;
        Check(Call(events[i],{},{0,P(event),0,0,0,0,0,0,15})&255);
        std::printf("%d %d %d %d ",speed,play.Visible(),pause.Visible(),ending);
    }
    void Toggle(PauseCase c) {
        Byte(P(view)+0x4c8)=0;
        Byte(P(view)+0x4be)=c.Blocked();
        Byte(P(view)+0x490)=c.Depth()!=0;
        Word(P(view)+0x484)=c.Depth();
        Byte(0x152b8b0)=Byte(P(&play)+0x78)=c.Play();
        Byte(P(&pause)+0x78)=!c.Play();
        if (c.Shortcut()) Call(0xa8e0d0);
        else {
            U event[12]{};
            event[6]=1;
            Check(Call(events[0],{},{0,P(event),0,0,0,0,0,0,15})&255);
        }
        PauseState(c,Byte(0x152b8b0),play.Visible(),pause.Visible(),
                   int(Word(P(view)+0x484)),Byte(P(view)+0x490));
    }
    void State() {
        U owner=Call(0xbf7830);
        Check(!owner || owner==P(panel));
        std::printf("%d %d %d %d %d ",!!owner,Byte(0x152b8a8),Byte(0x152b8b0),
                    Byte(0x152b8b1),int(Word(0x152b8ac)));
    }
    void Life(int i) {
        std::printf("life %d ",i);
        Check(Call(0xbf7840)==0x152b8a4 && !Word(0x152b8b4));
        State();
        Word(0x18ca63c)=P(view);
        Byte(0x18ca540)=0;
        Byte(P(view)+0x4bc)=1;
        Call(0xbf7880);
        speed=i%21-10;
        Call(0xbf7d00);
        Byte(0x152b8b0)=i&1;
        Byte(0x152b8b1)=(i>>1)&1;
        Call(0xbf7870);
        State();
        Byte(0x18ca540)=(i>>2)&1;
        Byte(P(view)+0x4bc)=i/8%3==1;
        if (i/8%3==2) Word(0x18ca63c)=0;
        Call(0xbf79c0);
        State();
        std::puts("");
    }
    void ResetSpeed() { Call(0xa82bf0); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return replayhud::Run<replayhud::Original>(argc,argv);
}
