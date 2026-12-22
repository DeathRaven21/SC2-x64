#include "world_view.h"
#include "../userpanel_fixture.h"

namespace worldselect {
struct Panel : Original {
    using Original::Original;
    void Probe(U i) {
        PanelCase p(i);
        Apply(p.setup);
        script32::State ui;
        U host[16]{};
        host[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(host);
        Word(0x18ca654)=P(ui.wrapper);
        view.data[0x28/4]=P(ui.wrapper);
        auto& u=units[0].data;
        U army=p.army==255?~0u:p.army;
        u[0x180/4]=P(&army);
        u[0x1a8/4]=p.id;
        u[0x290/4]=(i&1)|((i&2)<<7)|((i&4)<<14);
        u[0x298/4]=(i&8)?1:0;
        std::memcpy(u+0x64/4,&p.health,4);
        std::memcpy(u+0x68/4,&p.maximum,4);
        std::memcpy(u+0x254/4,&p.fuel,4);
        std::memcpy(u+0x260/4,&p.work,4);
        std::memcpy(u+0x264/4,p.count,sizeof(p.count));
        std::memcpy(u+0x628/4,&p.buildRate,4);
        std::memcpy(u+0x630/4,&p.repairRate,4);
        U bp[0x90/4]{},abilities[2][0x38/4]{};
        std::memcpy(bp+0x68/4,"aim",4);
        bp[0x78/4]=3;
        bp[0x7c/4]=15;
        for (U j=0;j<2;++j) {
            abilities[j][1]=P(bp);
            abilities[j][0x14/4]=(i+j)%2;
        }
        u[0x4e8/4]=P(abilities);
        u[0x4ec/4]=P(abilities+p.abilities);
        if (i&16) Call(0xab4ff0,{P(u+0x678/4),units[1].Address()});
        Call(0x500e80,{0x1528284,0,0,0,0,P(ui.wrapper)});
        Call(0x426690,{},{ui.Get(),U(ui.Top())});
        U c=Call(0x5b6f90,{0,view.data[0x30/4]},{P("TRANSPORTATION")});
        U category[5]{};
        Call(0x5cfae0,{0,P(ui.wrapper)},{P(category),c});
        blueprint32::Set(ui.Get(),category,"transport");
        blueprint32::Release(category);
        CheckContext(!ui.Run(initPanel) && !ui.Run("__blueprints={};categories={TRANSPORTATION=transport};last={}"));
        orders32::Attach(ui,units[0],"commander");
        orders32::Attach(ui,units[1],"other");
        orders32::Attach(ui,units[2],"last");
        Call(0x426690,{},{ui.Get(),U(ui.Top())});
        U functions[][7]={
            {0x133b3ac,P("GetUnitId"),P(""),P(""),0,0xab9ba0},
            {0x133b3ac,P("GetEntityId"),P(""),P(""),0,0xab9d00},
            {0x133b3ac,P("GetBlueprint"),P(""),P(""),0,0xab9e80},
            {0x133b3ac,P("IsAutoMode"),P(""),P(""),0,0xaba3e0},
            {0x133b3ac,P("IsAutoSurfaceMode"),P(""),P(""),0,0xaba530},
            {0x133b3ac,P("IsRepeatQueue"),P(""),P(""),0,0xaba680},
            {0x133b3ac,P("IsInCategory"),P(""),P(""),0,0xaba7d0},
            {0x133b3ac,P("GetHealth"),P(""),P(""),0,0xabb880},
            {0x133b3ac,P("GetMaxHealth"),P(""),P(""),0,0xabb9c0},
            {0x133b3ac,P("GetBuildRate"),P(""),P(""),0,0xabbb00},
            {0x133b3ac,P("GetRepairRate"),P(""),P(""),0,0xabbc60},
            {0x133b3ac,P("IsDead"),P(""),P(""),0,0xabbdc0},
            {0x133b3ac,P("IsIdle"),P(""),P(""),0,0xabbf20},
            {0x133b3ac,P("GetCreator"),P(""),P(""),0,0xabc3d0},
            {0x133b3ac,P("GetPosition"),P(""),P(""),0,0xabc550},
            {0x133b3ac,P("GetArmy"),P(""),P(""),0,0xabc6e0},
            {0x133b3ac,P("GetFuelRatio"),P(""),P(""),0,0xabc830},
            {0x133b3ac,P("GetWorkProgress"),P(""),P(""),0,0xabcc20},
            {0x133b3ac,P("GetMissileInfo"),P(""),P(""),0,0xabd450},
            {0x133b3ac,P("IsAbilityEnabled"),P(""),P(""),0,0xabd840},
            {0x133b3ac,P("ParseEntityCategory"),P(""),P(""),0,0xaae400},
            {0x133b3ac,P("EntityCategoryFilterOut"),P(""),P(""),0,0xaaeb40},
            {0x133b3ac,P("EntityCategoryContains"),P(""),P(""),0,0xaae570},
            {0x133b3ac,P("EntityCategoryFilterDown"),P(""),P(""),0,0xaae7b0},
            {0x133b3ac,P("GetUnitBlueprintByName"),P(""),P(""),0,0xab4b00}
        };
        for (auto& f:functions) Call(0x501450,{0,P(f)},{P(ui.wrapper)});
        CheckContext(!ui.Top());
        CheckContext(!ui.Run("for _,o in ipairs({commander,other,last}) do setmetatable(o,{__index=_G}) end"));
        if (ui.Run(panelScript)) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
        CheckContext(!ui.Top());
        std::printf("%s\n",blueprint32::Result(ui).c_str());
        for (auto& actor:units) orders32::Detach(actor);
        CheckContext(!ui.Run("assert(last:IsDead() and not last:IsIdle())"));
        Call(0xab4ff0,{P(u+0x678/4),0});
        Word(0x18ca654)=Word(0x18ca5d0)=0;
    }
};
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
    Call(0x1066540);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    for (auto ctor:{0xab9bb0,0xab9d10,0xab9e90,0xaba3f0,0xaba540,0xaba690,0xaba7e0,0xabb890,0xabb9d0,0xabbb10,0xabbc70,0xabbdd0,0xabbf30,0xabc3e0,0xabc560,0xabc6f0,0xabc840,0xabcc30,0xabd460,0xabd850,0x108de40,0xaae580,0xaae7c0,0x108de70,0xab4b10})
        Call(ctor);
    {
        auto data=worldselect::ContextCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Data grids;
        int count=argc>1?std::atoi(argv[1]):1024;
        for (int i=0;i<count;++i) worldselect::Panel(grids,catalog.rules).Probe(i);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
