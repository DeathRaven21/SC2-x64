#include "world_view.h"
#include "../commanddata_fixture.h"

namespace worldselect {
static category32::Category& Category(U p) {
    return *reinterpret_cast<category32::Category*>(p);
}
static void SetCategory(U address,U rules,U mask) {
    auto& c=Category(address);
    c.Init();
    c.helper=rules;
    for (U i=0;i<8;++i) if ((mask>>i)&1) c.Add(i);
}
static void Case(Data& grid,U rules,U n) {
    CapPlan plan(n);
    script32::State ui;
    Original driver(grid,rules);
    driver.Apply(plan.p);
    Call(0x500e80,{0x1528284,0,0,0,0,P(ui.wrapper)});
    if (ui.Top()!=1) std::abort();
    Call(0x426690,{},{ui.Get(),1});
    Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    blueprint32::Run(ui,initialize);
    for (U i=0;i<4;++i) {
        U bp=Word(driver.commands[i]+0xcc);
        Category(bp+0x578).Reset();
        SetCategory(bp+0x578,rules,plan.build[i]);
    }
    U army=P(driver.view.army);
    SetCategory(army+0x1b8,rules,plan.army);
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        U obj=unit.Address();
        Word(obj+0x180)=army;
        Word(obj+0x5c0)=plan.available[i] ? Word(obj+0x1ac) : 0;
        SetCategory(obj+0x5c8,rules,plan.blocked[i]);
        Word(obj+0x668)=plan.commands[i];
        Word(obj+0x66c)=plan.toggles[i];
        orders32::Attach(ui,unit,i==0?"a":i==1?"b":"c");
    }
    orders32::Unit expired;
    expired.Init(15);
    orders32::Attach(ui,expired,"expired");
    orders32::Detach(expired);
    blueprint32::Run(ui,Query(n));
    std::printf("%u %s\n",n,blueprint32::Result(ui).c_str());
    for (auto& unit:driver.units) {
        orders32::Detach(unit);
        Category(unit.Address()+0x5c8).Reset();
    }
    Category(army+0x1b8).Reset();
}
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
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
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
