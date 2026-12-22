#include "frontend_scene.h"
#include "world_view.h"
#include "../constructorder_fixture.h"

namespace worldselect {
using frontend32::Byte;
using frontend32::Check;
constexpr U panel=0x18f37f8;
static char* Path(U p) { return reinterpret_cast<char*>(p+0x140); }
extern "C" __attribute__((used)) void __cdecl SetBuildTexture(U item,const char* path) {
    std::snprintf(Path(item),128,"%s",path?path:"");
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetBuildTexture;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl RefreshBuild(U item) {
    Changed(Word(item+0x1f0));
}
static __attribute__((naked)) void Refresh() {
    asm volatile("pushl %eax;call _RefreshBuild;addl $4,%esp;ret");
}
static void __thiscall Play(void*,U* name) {
    Sound(reinterpret_cast<const char*>(name[1]));
}
static void __cdecl Issued(U vec) {
    Show(0xc01);
    for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
}
static void Observe() {
    static U sound[8]{};
    sound[7]=P(reinterpret_cast<void*>(Play));
    Word(0x18f0c20)=P(sound);
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    HookJump(0xb10000,reinterpret_cast<void*>(Refresh));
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

static void Case(Data& grid,U rules,script32::State& vm,U n) {
    OrderPlan plan{n};
    Original driver(grid,rules);
    driver.Apply(plan.Setup());
    Word(driver.view.Address()+0x28)=P(vm.wrapper);
    Check(!vm.Run("result=''"));
    Call(0xbd0220);
    U upgrades[3][8]{};
    for (U i=0;i<3;++i) {
        U u=driver.units[i].Address(),bp=Word(u+0x1ac);
        Word(u+0x180)=P(driver.view.army);
        Word(u+0x5c0)=bp;
        Byte(bp+0x3d1)=plan.Single(plan.Setup().units[i].category);
        if (plan.Alternate(i)) Word(u+0x684)=driver.f[i].Address();
        if (plan.Module(i)) {
            upgrades[i][0]=plan.Locked(i);
            std::strcpy(reinterpret_cast<char*>(upgrades[i]+2),"MoDuLe");
            upgrades[i][6]=6;
            upgrades[i][7]=15;
            Word(u+0x530)=P(upgrades[i]);
            Word(u+0x534)=P(upgrades[i]+8);
        }
    }
    if (plan.Current()) {
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,driver.units[0].Address()});
    }
    U bp=Call(0x5b6f60,{0,rules},{plan.Target()});
    Word(bp+0x7b4)=plan.Motion();
    frontend32::Scene scene,tip;
    scene.Reset(true,true);
    tip.Reset(true,true);
    Word(0x18f4f78)=tip.Address();
    Byte(0x18f505c)=1;
    Word(panel)=scene.Address();
    std::strcpy(reinterpret_cast<char*>(panel+0x94),"wheel");
    Word(panel+0xa4)=5;
    frontend32::Control controls[10],mark,box;
    U defs[10][24]{};
    for (U i=0;i<10;++i) {
        auto& c=controls[i];
        c.Init(("buildbar_slot"+std::to_string(i+1)).c_str());
        c.data[0x48/4]=P(defs[i]);
        defs[i][0x5c/4]=plan.Index();
        c.data[0x50/4]=plan.Match(i)?bp:0;
        c.data[0x54/4]=plan.Button()?7:1;
        c.data[0x1f0/4]=i;
        c.Flag(0x9d)=1;
        if (plan.Present(i)) scene.Add(c);
    }
    std::string suffix=std::to_string(plan.Index()+1);
    mark.Init(("addon_checkmark_"+suffix).c_str());
    box.Init(("addon_checkbox_"+suffix).c_str());
    scene.Add(mark);scene.Add(box);
    std::printf("%u ",n);
    if (plan.Wrapper())
        Call(0xbd9fd0,{},{driver.Selection(),bp,U(plan.Quantity())});
    else Call(0xbda0a0,{},{driver.Selection(),plan.Missing()?0:bp,
                            plan.NoControl()?0:controls[plan.Slot()].Address(),U(plan.Quantity())});
    for (U i=0;i<3;++i) { Read(driver.q[i]);Read(driver.f[i]); }
    for (auto& c:controls) State(c.Flag(0x9d),Path(c.Address()));
    auto outcome=blueprint32::Result(vm);
    Labels(tip.Visible(),box.Flag(0x78),Path(mark.Address()),outcome.c_str());
    Word(0x18f4f78)=0;
    Byte(0x18f505c)=0;
    Call(0xbd0350);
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
        bind32::EntitiesSession catalog(worldselect::BuildRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Observe();
        script32::State vm;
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
