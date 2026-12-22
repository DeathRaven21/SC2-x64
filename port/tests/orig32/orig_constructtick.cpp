#include "frontend_scene.h"
#include "world_view.h"
#include "../constructtick_fixture.h"

namespace worldselect {
using frontend32::Byte;
constexpr U panel=0x18f37f8;
static U __fastcall Event(U p,U,U* e) { Radio(Word(p+0x50),e[0]);return 1; }
static void __stdcall QueueUpdate(U p) {
    frontend32::Check(p==panel);
    Queue(Byte(p+4),Byte(p+5));
}
static void __stdcall TipUpdate(U p) { frontend32::Check(p==panel);Tip(); }
static void __stdcall SetLabel(U p,const stats32::Text* s,U a,U b) {
    frontend32::Check(p==Word(panel+0x24) && !a && !b);
    Label(s->c_str());
}
extern "C" __attribute__((used)) void __cdecl TickImage(U item,U texture) {
    Texture(Word(item+0x50),texture-0x100);
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl %edi;pushl 8(%esp);call _TickImage;addl $8,%esp;ret $4");
}
static void Redirect() {
    HookJump(0xb1f380,reinterpret_cast<void*>(Image));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xbd6c40,reinterpret_cast<void*>(QueueUpdate));
    HookJump(0xbd8490,reinterpret_cast<void*>(TipUpdate));
}

static void Case(Data& grid,U rules,U n) {
    TickPlan plan(n);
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
        Byte(entity.Address()+0x220)=plan.Repeat(n,i);
        Byte(entity.Address()+0x221)=plan.Pause(n,i);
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
    std::memcpy(driver.view.army+0x204/4,&plan.limit,4);
    std::memcpy(driver.view.army+0x208/4,&plan.used,4);
    Word(panel)=plan.attached?scene.Address():0;
    Word(panel+0x24)=plan.cap?controls[4].Address():0;
    Byte(panel+4)=1;Byte(panel+5)=plan.active;
    std::printf("%u",n);
    Call(0xbd0d40);
    for (auto& c:controls) Control(c.Flag(0x78),c.Flag(0x95));
    std::printf(" %u%u\n",Byte(panel+4),Byte(panel+5));
    Word(driver.view.Address()+0x51c)=0;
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
