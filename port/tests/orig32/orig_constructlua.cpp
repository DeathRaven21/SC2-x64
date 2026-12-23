#include "frontend_scene.h"
#include "world_view.h"
#include "../constructlua_fixture.h"

namespace worldselect {
using frontend32::Byte;
using frontend32::Check;
constexpr U panel=0x18f37f8;
static U __fastcall Event(U p,U,U* e) { Radio(Word(p+0x50),e[0]);return 1; }
extern "C" __attribute__((used)) void __cdecl ToggleImage(U item,U texture) {
    Texture(Word(item+0x50),texture-0x100);
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl %edi;pushl 8(%esp);call _ToggleImage;addl $8,%esp;ret $4");
}
static void __thiscall Play(void*,U* name) {
    Sound(reinterpret_cast<const char*>(name[1]));
}
static void __cdecl Issued(U vec) {
    Show(0xc01);
    for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
}
static void __stdcall QueueView(U) { Show(0xff1); }
static void __stdcall Strip(U) { Show(0xff2); }
static void __cdecl Keys() { Show(0xff3); }
static void Observe() {
    HookJump(0xb1f380,reinterpret_cast<void*>(Image));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xbd5860,reinterpret_cast<void*>(Keys));
    HookJump(0xbd6c40,reinterpret_cast<void*>(QueueView));
    HookJump(0xbd2a90,reinterpret_cast<void*>(Strip));
    static U sound[8]{};
    sound[7]=P(reinterpret_cast<void*>(Play));
    Word(0x18f0c20)=P(sound);
    HookJump(0xa3d350,reinterpret_cast<void*>(Issued));
    Word(0x18ca66c)=Word(0x18ca770)=0;
}

static void Read(usercmd32::Queue& queue) {
    U range=queue.Commands();
    Show((Word(range+4)-Word(range))/8);
    for (U p=Word(range);p!=Word(range+4);p+=8) {
        auto cmd=Word(p);
        Show(Word(cmd+0xb0));
        Show(Call(0xaa69c0,{0,0,cmd}));
    }
}

static void Register(script32::State& vm) {
    constexpr U callbacks[]{0xbdc130,0xbdc1b0,0xbdc270,0xbdc330,0xbdc3f0,0xbdc4b0,0xbdc530,0xbdc700,0xbdc860};
    for (U i=0;i<9;++i) Call(0x1090800+i*16);
    U f=Word(0x1528298);
    for (int i=8;i>=0;--i) {
        Check(f==0x18f38a8+36*U(i) && Word(f+20)==callbacks[i] && !Word(f+24));
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        f=Word(f+16);
    }
    Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
}

static void Case(Data& grid,U rules,script32::State& vm,U n) {
    LuaPlan plan(n);
    Original driver(grid,rules);
    driver.Apply(plan.Setup());
    auto& view=driver.view;
    Word(view.Address()+0x28)=P(vm.wrapper);
    U tree=view.Address()+0x68,links[3][2]{};
    Check(Call(0x532a30,{},{tree})==tree);
    for (U i=0;i<3;++i) {
        U u=driver.units[i].Address();
        Word(u+0x180)=P(view.army);
        Word(u+0x5c0)=Word(u+0x1ac);
        Byte(u+0x221)=plan.Checked(i);
        Call(0x532710,{P(links[i])},{tree,u,0x100});
    }
    Call(0xbd0220);
    U builders=view.Address()+0x4d8;
    Call(0x9c5d40,{0,0,0,0,builders});
    Byte(0x18ca540)=plan.Pad();
    Byte(panel+5)=plan.Active();
    Word(panel+0x78)=1;
    U bp=Call(0x5b6f60,{0,rules},{10});
    Word(bp+0x7b4)=plan.Placement()?0:1;
    U members[3]{};
    Check(Call(0xbd1250,{},{P(members)})==P(members));
    frontend32::Scene scene;
    frontend32::Control controls[8],slots[10];
    U defs[8][39]{};
    scene.Reset(true,true);
    Word(panel)=scene.Address();
    for (U i=0;i<8;++i) {
        auto& c=controls[i];
        c.Init(plan.Name(i).c_str());
        c.Flag(0x78)=plan.Visible(i);
        c.Flag(0x95)=plan.Checked(i);
        c.Flag(0x9d)=1;
        c.data[0x50/4]=plan.Id(i);
        c.data[0x48/4]=c.data[0x7c/4]=P(defs[i]);
        for (U k=0;k<8;++k) defs[i][28+k]=0x100+k;
        if (plan.Included(i)) scene.Add(c);
    }
    for (U i=0;i<10;++i) {
        slots[i].Init(("buildbar_slot"+std::to_string(i+1)).c_str());
        slots[i].data[0x50/4]=plan.Match(i)?bp:0;
        if (plan.Present(i)) scene.Add(slots[i]);
    }
    std::printf("%u ",n);
    Check(!vm.Run(plan.Calls().c_str()));
    Word(view.Address()+0x4c0)=plan.Focus()?0:~0u;
    view.armies[0]=plan.PresentArmy()?P(view.army):0;
    Check(!vm.Run(plan.Pause().c_str()));
    Word(view.Address()+0x4c0)=0;
    view.armies[0]=P(view.army);
    Check(!vm.Run(plan.Build().c_str()));
    for (auto& c:controls) Control(c.Flag(0x78),c.Flag(0x95));
    for (U i=0;i<3;++i) {
        Show(Byte(driver.units[i].Address()+0x221));
        Read(driver.q[i]);
    }
    auto result=blueprint32::Result(vm);
    Report(driver.Mask(builders),Word(panel+0x78),result.c_str());
    Call(0x9c2560,{P(members)});
    Call(0x9c69a0,{builders});
    Byte(0x18ca540)=0;
    Call(0xbd0350);
    for (auto& link:links) Call(0x5328a0,{P(link)});
    Call(0x532ae0,{},{tree});
    Check(!vm.Top());
}
} // namespace worldselect
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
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
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::TickRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Observe();
        script32::State vm;
        worldselect::Register(vm);
        if (vm.Run(worldselect::commandMode)) return 3;
        std::uint32_t owner[16]{};
        owner[0x30/4]=P(vm.wrapper);
        bvser32::Word(0x18ca5d0)=P(owner);
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,vm,i);
        bvser32::Word(0x18ca5d0)=0;
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
