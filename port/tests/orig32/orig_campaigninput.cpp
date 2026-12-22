#include "campaign_menu.h"
#include "../campaigninput_fixture.h"

namespace campaigninput {
using campaignmenu::Word;
using campaignmenu::self;
using campaignmenu::Byte;
inline U expectedWheel,expectedMarker,expectedTooltip;
static void __cdecl Shown(U ptr) {
    Check(ptr==P(campaignmenu::screens[1].scene));
    std::printf(" show");
}
extern "C" __attribute__((used)) void __cdecl FocusWheel(U pointer) {
    Check(pointer==expectedWheel);std::printf(" focus");
}
static __attribute__((naked)) void Focus() {
    asm volatile("pushl %esi;call _FocusWheel;addl $4,%esp;ret");
}
static void __fastcall Mark(U control,U,U yes,U notify) {
    Check(control==expectedMarker && yes==1 && notify==1 && !Byte(control+0x95));
    Byte(control+0x95)=1;
    std::printf(" check");
}
static void __stdcall LabelText(U control,const stats32::Text* value,U a,U b) {
    Check(control==expectedTooltip && !a && !b);
    campaigninput::Text(value->c_str());
}
extern "C" __attribute__((used)) U __cdecl MakeTooltip(const char* table,const char* key,stats32::Text* out) {
    stats32::Init(*out,Localize(table,key).c_str());
    return P(out);
}
static __attribute__((naked)) void TooltipValue() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _MakeTooltip;addl $12,%esp;ret $4");
}
static void __cdecl Launch() { std::printf(" launch"); }
static void __stdcall Activate(U active) { Check(!active);std::printf(" off"); }
static void __fastcall MainMenu(U owner,U,U active) {
    Check(owner==0x18f6ae8 && active==1);std::printf(" main");
}
static void __fastcall LoadGames(U owner,U,U active) {
    Check(owner==0x18f73b0 && active==1 && Word(0x18f73b4)==1 && Byte(0x18f7402)==1);
    Word(0x18f73b4)=Byte(0x18f7402)=0;
    std::printf(" load");
}
static void __stdcall Cycle(U owner) { Check(owner==self);Refresh(int(Word(self+0x68))); }
static void __stdcall Operation(U owner,U i) { Check(owner==self);Select(int(Word(self+0x40)),int(i)); }
static void __stdcall Choose(U owner,const stats32::Text* arg) {
    Check(owner==self);Faction(arg->c_str());
}
static void __fastcall BackSound(U owner,U,const stats32::Text* arg) {
    Check(owner==0x18f0c20);Back(arg->c_str());
}
static U __cdecl SoundManager() { return 99; }
static U __stdcall GetEvent(U owner,const char* name,U sound) {
    Check(owner==99 && !Word(sound));
    Cue(name);
    return 0;
}

struct Original : campaignmenu::Original {
    U controls[Count][0xb0/4]{},vt[8]{};
    campaignmenu::Panel backdrop;
    Original() {
        for (int j=0;j<Count;++j) stats32::Init(*reinterpret_cast<stats32::Text*>(controls[j]+22),names[j]);
        expectedWheel=P(panels[1].wheel);
        expectedMarker=P(controls[Marker]);
        expectedTooltip=P(controls[Tooltip]);
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        vt[7]=P(reinterpret_cast<void*>(BackSound));
        Word(0x18f0c20)=P(vt);
        HookJump(0x475380,reinterpret_cast<void*>(Evict));
        HookJump(0xb28320,reinterpret_cast<void*>(Focus));
        HookJump(0xb1f4e0,reinterpret_cast<void*>(Mark));
        HookJump(0xb27a70,reinterpret_cast<void*>(TooltipValue));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelText));
        HookJump(0xc2db20,reinterpret_cast<void*>(Launch));
        HookJump(0xc2bf40,reinterpret_cast<void*>(Activate));
        HookJump(0xc59130,reinterpret_cast<void*>(MainMenu));
        HookJump(0xc8c6b0,reinterpret_cast<void*>(LoadGames));
        HookJump(0xc30d10,reinterpret_cast<void*>(Cycle));
        HookJump(0xc2cbc0,reinterpret_cast<void*>(Operation));
        HookJump(0xc2c710,reinterpret_cast<void*>(Choose));
        HookJump(0x50fd20,reinterpret_cast<void*>(SoundManager));
        HookJump(0x511c40,reinterpret_cast<void*>(GetEvent));
        HookJump(0xeff37c,reinterpret_cast<void*>(stats32::HostAtoi));
    }
    ~Original() {
        Word(0x18ca770)=Word(0x18f0c20)=Word(0x18f60dc)=0;
        for (auto& control:controls) stats32::Take(*reinterpret_cast<stats32::Text*>(control+22));
    }
    void Verify() {
        Trial t{trial.i};
        backdrop.scene[3]=backdrop.scene[2];
        for (int j=0;j<Count;++j) if (t.Has(j)) {
            auto& panel=j==Rings?backdrop:panels[j==Tooltip?1:0];
            panel.Add(controls[j]);
            Byte(P(controls[j])+0x78)=(t.i>>j)&1;
        }
        Word(0x18f60dc)=t.i%4?P(backdrop.scene):0;
        Byte(expectedMarker+0x95)=t.Marked();
        Byte(P(panels[0].scene)+0x24)=1;
        Byte(P(panels[1].scene)+0x24)=0;
        Word(self+4)=P(panels[1].scene);
        Byte(0x18f253c)=1;
        Byte(self+0x79)=(t.i&2)!=0;
        Call(0x405770,{0,self+8},{P(t.Faction()),U(std::strlen(t.Faction()))});
        Word(self+0x68)=t.i%5;
        Word(self+0x40)=t.i%6;
        if (t.i%4) sti32::strings::Insert(*reinterpret_cast<sti32::strings::RawMap*>(self+0x6c),
                                         {"highlight","test highlight"},true);
        constexpr U handlers[]{0xc31150,0xc31550,0xc31440,0xc316a0,0xc317a0,0xc31870,
                               0xc31930,0xc319a0,0xc31a10,0xc31aa0,0xc31bb0,0xc31c20,0xc31cb0};
        for (U a=0;a<13;++a) {
            U event[15]{t.Type(a)};
            event[6]=t.Key();event[10]=t.Axis();event[11]=std::uint16_t(t.Stick());event[14]=t.Button();
            stats32::Text arg{};
            stats32::Init(arg,t.Arg(a));
            U args[9]{P(controls[Source]),P(event)};
            std::memcpy(args+2,&arg,sizeof arg);
            Result(a,Call(handlers[a],{},{args[0],args[1],args[2],args[3],args[4],
                                           args[5],args[6],args[7],args[8]})&255);
        }
        U mask=0;
        for (int j=0;j<Count;++j) if (t.Has(j) && Byte(P(controls[j])+0x78)) mask|=1u<<j;
        Finish(mask,t.Has(Marker) && Byte(expectedMarker+0x95),Byte(self+0x79),Byte(0x18f253c),
               Byte(P(panels[0].scene)+0x24),Byte(P(panels[1].scene)+0x24));
    }
};
} // namespace campaigninput

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaignmenu::Run<campaigninput::Original>(argc,argv);
}