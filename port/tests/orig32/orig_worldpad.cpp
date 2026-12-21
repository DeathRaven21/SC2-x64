#include "world_input.h"
#include "../worldpad_fixture.h"

namespace worldselect {
struct PadTest : Input {
    using Input::Input;
    static inline const PadPlan* plan;
    static const char* Text(const U* name) {
        return name[6]<16?reinterpret_cast<const char*>(name+1):reinterpret_cast<const char*>(name[1]);
    }
    static void __thiscall Sound(void*,U* name) { std::printf("sound/%s ",Text(name)); }
    static void __cdecl Command(const char* key,...) { std::printf("cmd/%s ",key); }
    static void __stdcall Rotate(U enabled) { Show(220);Show(enabled&255); }
    static void __stdcall Hold(U down) { Show(221);Show(down&255); }
    static void __cdecl Accept() { Show(222); }
    static U __cdecl Cycle(U) { Show(223);return plan->group; }
    static void __stdcall Area(U,U) { Show(224); }
    static U __stdcall Shortcut(U slot,U* name) {
        return plan->mask && plan->Shortcut(slot,Text(name),plan->common);
    }
    static void __thiscall Reset(void*) { std::printf(" R"); }
    static U __cdecl CameraName(const char* key) { VerifyInput(!std::strcmp(key,"WorldCamera"));return 0; }
    static void __cdecl Expand(U view) { VerifyInput(view==Word(0x18ca63c));Show(240); }
    static void __cdecl Shoulder() { Show(241); }
    static U __cdecl Select(U,U view,U* event,U) {
        VerifyInput(view==Word(0x18ca63c) && event[14]==2);Show(225);return 0;
    }
    static void __cdecl Store() {}
    static void __cdecl Place(U view,U* event,U,U,U) {
        VerifyInput(view==Word(0x18ca63c) && event[0]==13);Show(228);
    }
    static void __cdecl Edit(U view,U* event,U,U id) {
        VerifyInput(view==Word(0x18ca63c) && event[0]==13 && id==42);Show(229);
    }
    static void Redirect() {
        HookJump(0x9c13a0,reinterpret_cast<void*>(CameraName));
        HookJump(0xc11da0,reinterpret_cast<void*>(Expand));
        HookJump(0xbfaeb0,reinterpret_cast<void*>(Shoulder));
        HookJump(0xc107f0,reinterpret_cast<void*>(Select));
        HookJump(0xc2b170,reinterpret_cast<void*>(Store));
        HookJump(0xa22ff0,reinterpret_cast<void*>(Place));
        HookJump(0xa238b0,reinterpret_cast<void*>(Edit));
        HookJump(0x421000,reinterpret_cast<void*>(Command));
        HookJump(0xbe4b90,reinterpret_cast<void*>(Rotate));
        HookJump(0xbe3140,reinterpret_cast<void*>(Hold));
        HookJump(0xc06e80,reinterpret_cast<void*>(Accept));
        HookJump(0xc11780,reinterpret_cast<void*>(Cycle));
        HookJump(0xc06fb0,reinterpret_cast<void*>(Area));
        HookJump(0xbcdb50,reinterpret_cast<void*>(Shortcut));
    }
    void Run(const PadPlan& p) {
        plan=&p;
        VerifyInput(!ui.Run(padScript));
        VerifyInput(!ui.Run(p.init.c_str()));
        U overlay[12]{},sound[8]{};
        U cameraSlots[35]{},camera=P(cameraSlots);
        cameraSlots[0x84/4]=P(reinterpret_cast<void*>(Reset));
        widget[0x134/4]=P(&camera);
        Byte(0x18f3b25)=p.cue;
        if (p.button==2 && p.style==5) Call(0xab4ff0,{view.Address()+0x51c,units[1].Address()});
        if (p.button==2 && p.style==4) view.data[0x524/4]=42;
        sound[7]=P(reinterpret_cast<void*>(Sound));
        Word(0x18f0c20)=P(sound);
        Word(0x18ca654)=P(ui.wrapper);
        Byte(0x18ca540)=1;
        Word(0x18f4e2c)=P(overlay);overlay[9]=p.visible;
        Byte(0x18f4e36)=p.suppressed;Word(0x18f4984)=p.accept;
        Byte(view.Address()+0x480)=p.first;Byte(view.Address()+0x489)=p.second;
        Byte(view.Address()+0x490)=p.third;
        Byte(view.Address()+0x488)=p.secondOn;Byte(view.Address()+0x4bc)=p.thirdOn;
        Byte(P(widget)+0x843)=p.right;Byte(P(widget)+0x844)=p.armed;
        Byte(P(widget)+0x842)=p.rotation;
        controller[0x8d8/4]=15;
        if (p.cue) {
            std::memcpy(controller+0x8c4/4,"confirm",8);
            controller[0x8d4/4]=7;
        }
        for (U j=0;j<3;++j) units[j].data[0x668/4]=p.caps[j];
        controller[0x8e0/4]=0x100;
        Show(Send(13,0,p.mods,p.button));
        Show(Byte(P(widget)+0x844));
        auto* stored=widget+0x250/4+24*p.button;
        U last=widget[0x158/4+p.button];
        if (p.button>=2 && p.button<=5) {
            Show(last);Show(stored[0]);Show(stored[1]);
        }
        Show(Send(15,0,p.mods,p.button));
        Show(Send(14,0,p.mods,p.button));
        Call(0xab4ff0,{view.Address()+0x51c,0});
        view.data[0x524/4]=~0u;
        if (p.button==2 && p.target) {
            units[0].data[0x180/4]=p.match?view.armies[0]:0;
            Call(0xab4ff0,{view.Address()+0x51c,units[0].Address()});
        }
        if (p.button==2 && p.area) view.data[0x4f4/4]=1;
        if (p.button==4 && p.area) Word(0x18f4998)=2;
        Show(Send(16,0,p.mods,p.button));
        Show(Byte(P(widget)+0x842));Show(Byte(P(widget)+0x82d));
        Show(Mask(Selection()));
        ShowQueues();
        if (p.button>=2 && p.button<=5 && last) Call(0x9f1f60,{0,P(stored)});
        if (p.button==2 && p.target) Call(0xab4ff0,{view.Address()+0x51c,0});
        Word(0x18f4e2c)=Word(0x18f4984)=Word(0x18f4998)=0;
        Word(0x18f0c20)=Word(0x18ca654)=0;
        Byte(0x18f4e36)=0;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    for (auto start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    clients::Init();
    HookJump(0x9a5820,reinterpret_cast<void*>(worldselect::Input::Key));
    worldselect::PadTest::Redirect();
    Call(0x10671e0);
    {
        auto data=worldselect::InputCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::PadTests<worldselect::PadTest>(catalog.rules,argc>1?std::atoi(argv[1]):2048);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    for (auto stop:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(stop);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
