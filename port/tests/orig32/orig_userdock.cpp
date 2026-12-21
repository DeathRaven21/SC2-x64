#include "world_view.h"
#include "../userdock_fixture.h"
#include <memory>

namespace worldselect {
static void __cdecl Observe(U vec) {
    Show(0xc01);
    for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
}
static void Case(Data& grid,U rules,U n) {
    DockCase plan(n);
    script32::State ui;
    orders32::Unit units[unitCount];
    U slots[16]{};
    unitmap32::DB<unitCount> entities;
    Original driver(grid,rules);
    std::unique_ptr<usercmd32::Queue> queues[unitCount];
    driver.Apply(plan.queues);
    auto& view=driver.view;
    view.data[0x60/4]=P(entities.head);
    view.data[0x64/4]=unitCount;
    view.data[0x4c0/4]=plan.observer?~0u:0;
    if (plan.noOwner) view.armies[0]=0;
    for (U i=0;i<unitCount;++i) {
        auto& u=units[i];
        auto& p=plan.units[i];
        u.Init(p.id);
        U obj=u.Address();
        entities.nodes[i].key=p.id;
        entities.nodes[i].value=obj;
        Word(obj+0xc)=view.Address();
        std::memcpy(u.data+0x80/4,p.position,12);
        Word(obj+0xb8)=P(slots);
        Word(obj+0xbc)=P(slots+p.attached);
        Word(obj+0x124)=p.layer;
        Word(obj+0x15c)=p.building|(U(p.dead)<<8);
        Word(obj+0x180)=p.foreign?0:P(view.army);
        Word(obj+0x1ac)=Call(0x5b6f60,{0,rules},{p.ordinal});
        Word(Word(obj+0x1ac)+0x7fc)=plan.capacity;
        Word(obj+0x290)=U(p.busy)<<16;
        Word(obj+0x668)=p.caps;
        auto& q=queues[i];
        q=std::make_unique<usercmd32::Queue>(obj);
        Word(obj+0x680)=q->Address();
        if (p.queued) q->Add(driver.commands[i%4],3,~0u);
        if (p.selected) {
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{driver.Selection(),obj});
        }
    }
    Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    Show(n);
    blueprint32::Run(ui,plan.script);
    for (auto& q:queues) {
        U v=q->Commands();
        Show((Word(v+4)-Word(v))/8);
        for (U i=Word(v);i<Word(v+4);i+=8) {
            U cmd=Word(i);
            Show(Word(cmd+0xb0));
            Show(Call(0xaa6880,{0,0,0,0,0,cmd}));
        }
    }
    CheckSort(n,[](Candidate* first,Candidate* last,U budget,bool capacity) {
        Call(capacity?0xa4a0a0:0xa49f40,{},{P(first),P(last),budget,0});
    });
    std::putchar('\n');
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
    Call(0x108b280);
    HookJump(0xa3d350,reinterpret_cast<void*>(worldselect::Observe));
    {
        bind32::EntitiesSession catalog(worldselect::records);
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
