#include "frontend_scene.h"
#include "world_view.h"
#include "../constructwheel_fixture.h"

namespace worldselect {
using frontend32::Byte;
static U refresh=0,writes=0;
static char* Text(U p) { return reinterpret_cast<char*>(p+0x140); }
static void __stdcall SetLabel(U p,const stats32::Text* value,U,U) {
    ++writes;
    std::snprintf(Text(p),96,"%s",value->c_str());
}
static void State() { ++refresh; }
static U __fastcall Tint(const char* name) { return Color(name); }
static void Observe() {
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb10000,reinterpret_cast<void*>(State));
    HookJump(0xb27c40,reinterpret_cast<void*>(Tint));
}
static void Case(Data& grid,U rules,U n) {
    WheelPlan plan{n};
    TipCase cost(n);
    Original driver(grid,rules);
    driver.Apply(plan.Setup());
    constexpr U panel=0x18f37f8;
    Call(0xbd0220);
    Byte(0x18ca540)=1;
    U obj=driver.units[0].Address();
    Word(obj+0x260)=BitsOf(plan.Percent());
    Word(obj+0x5c0+0x84)=BitsOf(cost.energy);
    Word(obj+0x5c0+0x88)=BitsOf(cost.mass);
    Word(obj+0x5c0+0x8c)=BitsOf(cost.duration);
    if (!plan.Focus()) Word(driver.view.Address()+0x4c0)=~0u;
    driver.view.army[0x98/4]=BitsOf(cost.supplyEnergy);
    driver.view.army[0x9c/4]=BitsOf(cost.supplyMass);
    U records[8]{};
    for (U i=0;i<8;++i) {
        U bp=records[i]=Call(0x5b6f60,{0,rules},{i});
        Word(bp+0x520)=BitsOf(plan.CostEnergy(i));
        Word(bp+0x524)=BitsOf(plan.CostMass(i));
        Word(bp+0x504)=BitsOf(cost.time);
    }
    Word(obj+0x180)=P(driver.view.army);
    Word(obj+0x5c0)=Word(obj+0x1ac);
    if (plan.Current()) {
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,obj});
    }
    auto& queue=plan.Alternate() ? driver.f[0] : driver.q[0];
    if (plan.Alternate()) Word(obj+0x684)=queue.Address();
    for (U i=0;i<plan.Size();++i) {
        U data[15]{i+100,~0u,0x3f800000};
        data[7]=Call(0x5b6f60,{0,rules},{plan.Blueprint(i)});
        data[14]=15;
        U command=driver.db.Create(P(data),true,1);
        Call(0xaa7360,{},{command,2,plan.Type(i)});
        Word(command+0x9c)=plan.Amount(i);
        queue.Add(command,3,~0u);
    }
    frontend32::Scene scene;
    scene.Reset(true,true);
    Word(panel)=scene.Address();
    frontend32::Control controls[Size];
    U definitions[8][24]{},children[8]{};
    for (U i=0;i<Size;++i) {
        auto& c=controls[i];
        c.Init(WheelKey(i).c_str());
        if (plan.Present(i)) scene.Add(c);
        if (i<8) {
            children[i]=c.Address();
            definitions[i][0x5c/4]=i;
            c.data[0x48/4]=P(definitions[i]);
            c.data[0x50/4]=plan.Filled(i)?records[plan.Product(i)]:0;
        }
        c.data[0xc4/4]=0x800+i;
        c.data[0xe8/4]=0x900+i;
        c.data[0xa4/4]=BitsOf(.75f);
        std::strcpy(Text(c.Address()),"seed");
    }
    auto& group=controls[Group];
    group.data[0x28/4]=P(children);
    group.data[0x2c/4]=P(children+8);
    group.data[0x80/4]=U(plan.Selected());
    Word(panel+0x88)=plan.Hovered()?records[n%8]:0;
    refresh=writes=0;
    Call(0xbd6c40,{},{panel});
    std::printf("%u %u %u",n,refresh,writes);
    for (U i=0;i<8;++i) Cell(Text(controls[Label+i].Address()),controls[i].data[0xc4/4],
                             controls[Progress+i].data[0xa4/4]);
    Button(controls[XButton].Flag(0x9d),controls[XButton].data[0x80/4],controls[XLabel].data[0xe8/4]);
    for (U i=Mass;i<=Time;++i) Cell(Text(controls[i].Address()),controls[i].data[0xe8/4],0);
    std::puts("");
    Call(0xbd0350);
    Byte(0x18ca540)=0;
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
        bind32::EntitiesSession catalog(worldselect::WheelRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Observe();
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
