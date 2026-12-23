#include "frontend_scene.h"
#include "world_view.h"
#include "../constructtick_fixture.h"

namespace worldselect {
using frontend32::Byte;
constexpr U panel=0x18f37f8;
static U __fastcall Event(U p,U,U* e) { Radio(Word(p+0x50),e[0]);return 1; }
extern "C" __attribute__((used)) void __cdecl ToggleImage(U item,U texture) {
    Texture(Word(item+0x50),texture-0x100);
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl %edi;pushl 8(%esp);call _ToggleImage;addl $8,%esp;ret $4");
}
static void Redirect() {
    HookJump(0xb1f380,reinterpret_cast<void*>(Image));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
}

static void Case(Data& grid,U rules,U n) {
    TickPlan plan(n);
    orders32::Unit units[25];
    Original driver(grid,rules);
    Word(driver.view.Address()+0x4c0)=plan.focus;
    U tree=driver.view.Address()+0x68,links[25][2]{};
    frontend32::Check(Call(0x532a30,{},{tree})==tree);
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
        Byte(entity.Address()+0x220)=plan.Repeat(n,i);
        Byte(entity.Address()+0x221)=plan.Pause(n,i);
        if (i<plan.count || plan.point) Call(0x532710,{P(links[i])},{tree,entity.Address(),0x100});
        if (i==plan.count) break;
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{driver.Selection(),entity.Address()});
    }
    auto* cursor=units+plan.count;
    Word(driver.view.Address()+0x51c)=plan.point?cursor->Address()+8:0;
    U result[3]{};
    Call(0xbd0220);
    if (Call(0xbd1250,{},{P(result)})!=P(result)) std::abort();
    frontend32::Scene scene;
    frontend32::Control controls[5];
    U defs[5][39]{};
    scene.Reset(true,true);
    for (unsigned i=0;i<5;++i) {
        auto& c=controls[i];
        c.Init(indicators[i]);
        c.Flag(0x78)=(n>>i)&1;
        c.Flag(0x95)=(n>>(i+1))&1;
        c.Flag(0x9d)=n%5!=i;
        c.data[0x98/4]=(i+n)%3;
        c.data[0x50/4]=i;
        c.data[0x48/4]=c.data[0x7c/4]=P(defs[i]);
        for (unsigned k=0;k<8;++k) defs[i][28+k]=0x100+k;
        scene.Add(c);
    }
    Word(panel)=scene.Address();
    std::printf("%u ",n);
    auto toggle=[&](bool pause) {
        if (n%5==0) { Call(pause?0xbd9ad0:0xbd9860);return; }
        U event[16]{n%7 ? 16u : 15u};
        event[0x18/4]=n%3 ? 1 : 3;
        event[0x38/4]=pause?9:8;
        U fn=plan.pad?0xbda810:(pause?0xbdbf10:0xbdbea0);
        U handled=Call(fn,{},{controls[0].Address(),P(event),0,0,0,0,0,0,15});
        std::printf(" h%u",handled&255);
    };
    for (U pass=0;pass<3;++pass) {
        switch ((pass+n/5)%3) {
        case 0: toggle(false);break;
        case 1: toggle(true);break;
        case 2: Call(0xbd9db0,{},{(n>>3)&1});break;
        }
        for (auto& c:controls) Control(c.Flag(0x78),c.Flag(0x95));
        for (U i=0;i<=plan.count;++i)
            Control(Byte(units[i].Address()+0x220),Byte(units[i].Address()+0x221));
        std::printf("|");
    }
    std::puts("");
    Word(driver.view.Address()+0x51c)=0;
    for (U i=0;i<=plan.count;++i) if (links[i][0]) Call(0x5328a0,{P(links[i])});
    Call(0x532ae0,{},{tree});
    Call(0x9c2560,{P(result)});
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
        bind32::EntitiesSession catalog(worldselect::TickRecords().c_str());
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
