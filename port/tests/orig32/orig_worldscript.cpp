#include "world_view.h"
#include "../worldscript_fixture.h"

namespace worldselect {
struct CheckWorld : Original {
    using Original::Original;
    std::string Test(U action,U mode,bool entity,U keys) {
        script32::State ui;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        Check(!ui.Run(script));
        auto flags="mode="+std::to_string(mode)+(action==0x4000000?" ability=true":" ability=false");
        Check(!ui.Run(flags.c_str()));
        for (U j=0;j<3;++j) orders32::Attach(ui,units[j],names[j]);
        U event[32]{1,action};
        float position[]{22.5f,4,18.5f};
        std::memcpy(event+4,position,12);
        event[0x54/4]=keys;
        event[0x58/4]=~0u;
        if (entity) {
            event[7]=units[2].Address()+8;
            event[8]=units[2].data[2];
            units[2].data[2]=P(event+7);
        }
        Call(0xc24600,{},{P(event),view.Address(),0});
        Call(0x659980,{0,P(event+6)});
        Show(view.flag);
        for (auto& unit:units) orders32::Detach(unit);
        Word(0x18ca5d0)=0;
        return blueprint32::Result(ui);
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
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::ScriptOrders<worldselect::CheckWorld>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
