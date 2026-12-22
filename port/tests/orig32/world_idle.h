#pragma once
#include "world_input.h"
#include "../worldidle_fixture.h"

namespace worldselect {
struct IdleTest : Input {
    using Input::Input;
    U army[0x300/4]{};
    static void __cdecl Command(const char* key,...) { std::printf("%s ",key); }
    void Init(const IdlePlan& p) {
        view.armies[0]=P(army);
        if (p.observer) view.data[0x4c0/4]=~0u;
        for (U offset:{0x278,0x284,0x290}) Call(0x9ca190,{0,P(army)+offset});
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        VerifyInput(!ui.Run(idleScript));
        for (U j=0;j<3;++j) orders32::Attach(ui,units[j],j==0?"a":j==1?"b":"c");
        // Creating the first unit's script holder initializes a metatable slot.
        VerifyInput(ui.Top()==1);
        Call(0x426690,{},{ui.Get(),1});
        if (p.target<3) Call(0xab4ff0,{view.Address()+0x51c,units[p.target].Address()});
        Byte(0x18ca540)=1;Byte(P(widget)+0x843)=1;controller[0x8d8/4]=15;

        // Expire the same unit's weak references in all three collections.
        orders32::Unit expired;
        expired.Init(15);
        for (U f:{0xaa3380,0xaa3480,0xaa3400}) Call(f,{expired.Address(),P(army)});
        U& head=expired.data[2];
        while (head) {
            U link=head;
            head=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Set(U j,U kind,bool idle) {
        static constexpr U set[]{0xaa3380,0xaa3480,0xaa3400},clear[]{0xaa33a0,0xaa34a0,0xaa3420};
        Call(idle?set[kind]:clear[kind],{units[j].Address(),P(army)});
    }
    void Next(bool factory) {
        Show(factory?Send(16,0,0,3):(Call(0xc11170,{},{view.Address()})&255));
        Show(Mask(Selection()));
    }
    void Inspect() {
        VerifyInput(!ui.Run("inspectIdle()"));
        U copy[3]{};
        Call(0xaa3430,{P(army)},{P(copy)});
        Show(Mask(P(copy)));
        Call(0x9ca100,{0,P(copy)});
    }
    void Finish() {
        ShowQueues();
        Call(0xab4ff0,{view.Address()+0x51c,0});
        for (U offset:{0x278,0x284,0x290}) Call(0x9ca100,{0,P(army)+offset});
        for (auto& unit:units) orders32::Detach(unit);
    }
};
} // namespace worldselect

template<class Test>
int RunIdle(int argc,char** argv,const char* definitions,Test test) {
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
    for (auto init:{0x1066560,0x108dfc0,0x108dfd0,0x108dfe0}) Call(init);
    HookJump(0x421000,reinterpret_cast<void*>(worldselect::IdleTest::Command));
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(definitions);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        test(catalog.rules,argc>1?std::atoi(argv[1]):1024);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    for (auto stop:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(stop);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
    return 0;
}
