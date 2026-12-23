#pragma once
#include "frontend_scene.h"
#include "blueprint.h"
#include "../objectivepanel_fixture.h"

namespace objectivepanel {
using frontend32::Byte;
using bvser32::Word;
using frontend32::Control;
using frontend32::Scene;
static Control* items;
static Scene *screen,*status;
static int Index(U address) {
    for (int k=0;k<Count;++k) if (items[k].Address()==address) return k;
    Check(false);
    return -1;
}
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return !std::strcmp(alias,"objectives")?screen->Address():status->Address();
}
static void __cdecl Show(U p) {
    Check(screen->Address()==p && screen->Visible());
    mainmenu::Transition(true);
}
static void __cdecl Hide(U p) {
    Check(screen->Address()==p && !screen->Visible());
    mainmenu::Transition(false);
}
inline constexpr U pc[]{0xbf33c0,0xbf3460,0xbf3520,0xbf3590,0xbf3610,0xbf3690,0xbf3770};
static void Bind(const char* name,U f) {
    for (U j=0;j<7;++j) if (pc[j]==f) { mainmenu::Add(name,j);return; }
    Check(false);
}
static void __stdcall LabelText(U p,const stats32::Text* text,U a,U b) {
    Check(!a && !b);
    int index=Index(p);
    if (index==Progress) {
        // Tick compares the label's backing string before asking for another update.
        auto& value=*reinterpret_cast<stats32::Text*>(p+0x7c);
        stats32::Take(value);
        stats32::Init(value,text->c_str());
    }
    Label(index,std::string(text->c_str(),text->size));
}
extern "C" __attribute__((used)) void __cdecl ObjectiveTexture(U p,const char* path) {
    Texture(Index(p),path);
}
static __attribute__((naked)) void ImageSet() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ObjectiveTexture;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl ObjectiveArrow(U p,const char* normal,const char* down,
                                                           const char* over,const char* disabled) {
    Check(Index(p)==Arrow);
    for (const char* path:{normal,down,over,disabled}) Texture(Arrow,path);
}
static __attribute__((naked)) void ArrowSet() {
    asm volatile("pushl 12(%esp);pushl 12(%esp);pushl 12(%esp);pushl %edx;pushl %esi;"
                 "call _ObjectiveArrow;addl $20,%esp;ret $12");
}
static float Timer(U p) {
    float t;
    std::memcpy(&t,&Word(p),4);
    return t;
}
struct Original {
    Control controls[Count];
    Scene a,b,tip;
    Control widgets[6];
    script32::State vm;
    U session[0x570/4]{};
    explicit Original(U i) {
        tip.Reset(true,true);
        for (int k=0;k<6;++k) {
            widgets[k].Init(tips[k]);
            widgets[k].Flag(0x78)=(i+k)%3!=0;
            tip.Add(widgets[k]);
        }
        Word(0x18f4f78)=tip.Address();
        Word(0x18f4fac)=widgets[2].Address();
        Byte(0x18f505d)=0;
        for (U k=0;k<7;++k) Word(0x18f4fec+4*k)=i*41+k*11;
        items=controls;screen=&a;status=&b;
        a.Reset(i%3!=0,i%5!=0);
        b.Reset(true,true);
        for (int k=0;k<Count;++k) {
            controls[k].Init(names[k]);
            controls[k].Flag(0x78)=(i+k)%4!=0;
            controls[k].data[0xc4/4]=0xff001234u+U(k);
            (k==Status?b:a).Add(controls[k]);
        }
        stats32::Init(*reinterpret_cast<stats32::Text*>(controls[Progress].Address()+0x7c),"");
        Call(0x108ee50);
        Call(0x10912b0);
        Word(0x18f42ac)=Word(0x18f42b4)=0;
        Word(0x18f42d8)=Word(0x18f4308)=0;
        Check(!(Call(0xbf2ed0)&255) && !(Call(0xbf2f10)&255));
        Byte(0x18ca540)=Byte(0x18f3b25)=0;
        Word(0x18ca63c)=P(session);
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca770)=reinterpret_cast<U>(&Show);
        Word(0x18ca66c)=reinterpret_cast<U>(&objectivepanel::Hide);
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        float settings[]{Duration(i),Delay(i),Blink(i)};
        std::memcpy(&Word(0x151df94),settings,sizeof settings);
        Run(setup);
    }
    void Run(const std::string& code) { blueprint32::Run(vm,code); }
    void Initialize() {
        Call(0xbecbd0);
        U mask=0;
        for (int k=0;k<6;++k) mask|=U(widgets[k].Flag(0x78))<<k;
        Tooltip(mask,Byte(0x18f505d),Word(0x18f4f84)==widgets[0].Address(),
                Word(0x18f4f88)==widgets[1].Address(),reinterpret_cast<U*>(0x18f4fb4));
    }
    void Tick(float dt,bool hidden,bool blocked) {
        Byte(P(session)+0x560)=hidden;
        Byte(0x18f3b25)=blocked;
        U bits;
        std::memcpy(&bits,&dt,4);
        Call(0xbeebf0,{}, {bits});
    }
    void Toggle() { Call(0xbedab0); }
    void Hide() { Call(0xbf2ee0); }
    void Dump() {
        std::array<U,2> mask{};
        for (int k=0;k<Count;++k) mask[k/32]|=U(controls[k].Flag(0x78))<<(k%32);
        Controls(mask,Byte(0x18f4251));
        auto popup=Call(0xbf2ed0)&255;
        auto research=Call(0xbf2f00)&255;
        auto details=Call(0xbf2f10)&255;
        std::printf(" %u%u%u",popup,research,details);
        State(a.Visible(),Byte(0x18f4250),controls[Status].Flag(0x78),Word(0x18f42ac),
              Word(0x18f43d0),Byte(0x18f43c5),int(Word(0x18f42f0)),
              Timer(0x18f42b4),Timer(0x18f42b8),Timer(0x18f42bc));
        for (int k=0;k<4;++k) {
            auto& button=controls[Button+k];
            U op=button.data[0x50/4];
            int index=-1;
            for (U it=Word(0x18f4260);it<Word(0x18f4264);it+=4)
                if (Word(it)==op) index=int((it-Word(0x18f4260))/4);
            Check(!op || index>=0);
            Slot(button.Flag(0x78),controls[Image+k].data[0xc4/4],index);
        }
        Check(!vm.Top());
    }
    void Stop() {
        Call(0xbed810);
        stats32::Take(*reinterpret_cast<stats32::Text*>(controls[Progress].Address()+0x7c));
        Check(!Word(0x18f4240) && Word(0x18f4260)==Word(0x18f4264));
        Call(0x10bfed0);
        Call(0x10bee50);
        Word(0x18f4f78)=Word(0x18f4fac)=Word(0x18f4f84)=Word(0x18f4f88)=0;
        Word(0x18ca63c)=Word(0x18ca654)=Word(0x18ca770)=Word(0x18ca66c)=0;
        Check(!vm.Top());
    }
};
inline void Prepare() {
    frontend32::Prepare();
    frontend32::registration=Bind;
    frontend32::localize=Localize;
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelText));
    HookJump(0xb102c0,reinterpret_cast<void*>(ArrowSet));
    HookJump(0xb17f00,reinterpret_cast<void*>(ImageSet));
    Call(0x1066560);
    Call(0x10912d0);
    Call(0x10912e0);
}
} // namespace objectivepanel
