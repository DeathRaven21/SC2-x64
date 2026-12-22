#include "frontend_scene.h"
#include "world_view.h"
#include "../constructqueue_fixture.h"

namespace worldselect {
static void Case(Data& grid,U rules,U n) {
    QueuePlan plan{n};
    Original driver(grid,rules);
    driver.Apply(Tray(n));
    constexpr U panel=0x18f37f8;
    Call(0xbd0220);
    U obj=driver.units[0].Address();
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
    frontend32::Control button,icon;
    U def[24]{},event[16]{};
    button.Init("queue");
    button.data[0x48/4]=P(def);
    def[0x5c/4]=plan.Row();
    icon.Init(plan.Icon().c_str());
    icon.data[0x50/4]=plan.Clicked();
    if (plan.HasIcon()) scene.Add(icon);
    event[0x18/4]=plan.Code();
    event[0x20/4]=plan.Mods();
    std::printf("%u ",n);
    U handled=Call(0xbdb680,{},{button.Address(),P(event),0,0,0,0,0,0,15});
    std::printf("|%u",handled&255);
    U range=queue.Commands();
    for (U p=Word(range);p!=Word(range+4);p+=8) std::printf(" %u",Call(0xaa69c0,{0,0,Word(p)}));
    std::puts("");
    Call(0xbd0350);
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
