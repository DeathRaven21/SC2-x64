#include "world_view.h"
#include "../worldtarget_fixture.h"

namespace worldselect {
struct TargetQuery : Original {
    using Original::Original;
    void Query(const TargetPlan& p) {
        for (U i=0;i<3;++i) {
            auto& u=units[i].data;
            U bp=u[0x1ac/4];
            *reinterpret_cast<unsigned char*>(bp+0x2d6)=p.fly[i];
            Word(bp+0x7f8)=4;Word(bp+0x7fc)=p.slots;
            u[0x124/4]=p.layers[i];u[0x60/4]=p.flags[i];
            u[0x15c/4]|=p.building[i];
            u[0x290/4]=p.force[i]?0x100:0;
        }
        U t=p.target<3?units[p.target].Address():0;
        Show(Call(0xa1db50,{},{t,view.Address()})&255);
        Show(Call(0xa1dc30,{},{Selection(),t})&255);
        Show(Call(0xa1e170,{0,t},{Selection()})&255);
        Show(Call(0xa1e510,{},{Selection(),view.Address()})&255);
        Show(Call(0xa1e640,{},{view.Address(),t})&255);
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
        bind32::EntitiesSession catalog(worldselect::targetRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Targets<worldselect::TargetQuery>(catalog.rules,argc>1?std::atoi(argv[1]):4096);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
