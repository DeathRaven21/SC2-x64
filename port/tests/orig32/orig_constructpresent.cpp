#include "frontend_scene.h"
#include "world_view.h"
#include "../constructpresent_fixture.h"

namespace worldselect {
using frontend32::Byte;
using frontend32::Check;
constexpr U panel=0x18f37f8;
static bool accept;
static U target(U p) { return p?Word(p+0x1a8):0; }
static void __stdcall OnSelect(U,U group,U end) {
    Check(end==1);
    U mask=0,head=Word(group+4);
    for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)}))
        mask|=1u<<(Word(Word(p+16)+0x1a0)-12);
    Submit(mask);
}
static U __fastcall OnRadial(U p,U,U owner,U index) {
    Check(owner==panel);
    Radial(target(p),index);
    return accept;
}
static void __stdcall OnCycle(U owner,U step,U p) {
    Check(owner==panel);
    Cycle(target(p),step);
}
static void __stdcall OnStrip(U p) {
    if (p) Call(0xab4ff0,{panel+0x14,p});
    Strip(target(p),Word(panel+0x20));
}
static void __fastcall OnRadio(U p,U,U selected,U notify) {
    Check(p!=0);
    Radio(selected&255,notify&255);
}
static void Redirect() {
    HookJump(0xa8c3f0,reinterpret_cast<void*>(OnSelect));
    HookJump(0xbd1ab0,reinterpret_cast<void*>(OnRadial));
    HookJump(0xbd2470,reinterpret_cast<void*>(OnCycle));
    HookJump(0xbd4770,reinterpret_cast<void*>(Tabs));
    HookJump(0xbd2a90,reinterpret_cast<void*>(OnStrip));
    HookJump(0xbd5860,reinterpret_cast<void*>(Hotkeys));
    HookJump(0xbdbff0,reinterpret_cast<void*>(Reset));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(OnRadio));
    Word(0x18ca66c)=Word(0x18ca770)=0;
}

static void Case(Data& grid,U rules,U n) {
    PresentPlan plan(n);
    orders32::Unit units[25];
    Original driver(grid,rules);
    Word(driver.view.Address()+0x4c0)=plan.focus;
    *reinterpret_cast<unsigned char*>(0x18ca540)=plan.pad;
    for (U i=0;i<=plan.count;++i) {
        auto& entity=units[i];
        entity.Init(i+12);
        U ordinal=i==plan.count?(n/5)%10:plan.ordinal[i];
        U bp=Call(0x5b6f60,{0,rules},{ordinal});
        entity.data[0xc/4]=driver.view.Address();
        entity.data[0x180/4]=P(driver.view.army);
        entity.data[0x1ac/4]=bp;
        entity.data[0x5c0/4]=bp;
        if (i==plan.count) break;
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{driver.Selection(),entity.Address()});
    }
    auto* cursor=units+plan.count;
    Word(driver.view.Address()+0x51c)=plan.point?cursor->Address()+8:0;
    frontend32::Scene scene;
    frontend32::Control tab;
    scene.Reset(plan.held,true);
    tab.Init("rb_tab_1");
    scene.Add(tab);
    Call(0xbd0220);
    accept=plan.accepted;
    Word(panel)=plan.attached?scene.Address():0;
    Byte(panel+5)=plan.held;
    Byte(driver.view.Address()+0x560)=plan.hidden;
    Word(panel+0x20)=7;
    std::printf("%u",n);
    auto report=[&] {
        U selected=Word(panel+0x14);
        Snapshot(driver.Mask(panel+8),target(selected?selected-8:0),
                 Byte(panel+5),scene.Visible(),Word(panel+0x20));
    };
    Call(0xbd1920,{},{driver.Selection()});
    report();
    Word(panel+0x20)=9;
    Call(0xbd1920,{},{driver.Selection()});
    report();
    if (plan.forced || Call(0xbd1740,{},{panel}) || Call(0xbd1210)) {
        Call(0xbd1840,{},{plan.forced?cursor->Address():0u});
        report();
    }
    U empty[3]{};
    Call(0x9c5d40,{0,0,0,0,P(empty)});
    Call(0xbd1920,{},{P(empty)});
    report();
    Call(0x9c2560,{P(empty)});
    std::puts("");
    Word(driver.view.Address()+0x51c)=0;
    Call(0xbd0350);
    *reinterpret_cast<unsigned char*>(0x18ca540)=0;
}
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    worldselect::Redirect();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::BarRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
