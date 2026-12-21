#include "world_view.h"
#include "../worldattack_fixture.h"

namespace worldselect {
struct Check : Original {
    using Original::Original;
    void Test(const AttackPlan& p) {
        auto& a=units[0].data;
        auto& b=units[1].data;
        a[0x1ac/4]=Call(0x5b6f60,{0,view.data[0x30/4]},{p.owner});
        b[0x1ac/4]=Call(0x5b6f60,{0,view.data[0x30/4]},{p.structure?3u:5u});
        a[0x288/4]=p.movement;
        a[0x290/4]=p.overlay?0x100:0;
        a[0x124/4]=p.layer;
        b[0x124/4]=p.targetLayer;
        b[0x60/4]=p.flags;
        float origin[]{12.5f,3,18.5f},target[]{22.5f,-14,18.5f};
        std::memcpy(a+0x80/4,origin,12);
        std::memcpy(b+0x80/4,target,12);
        std::memcpy(view.data+0x510/4,target,12);
        U info[2][0x130/4]{};
        a[0x3a8/4]=P(info);
        a[0x3ac/4]=P(info+1+p.secondary);
        U weapon[0x88/4]{},bp=P(weapon),list=a[0x1ac/4]+0x8e4;
        U original[]{Word(list),Word(list+4)};
        Word(list)=P(&bp);
        Word(list+4)=P(&bp)+4;
        weapon[0x84/4]=p.pathType;
        U bits=1u<<(p.filter==3?4:5);
        auto limit=[&](U offset) {
            auto* set=info[0]+offset/4;
            set[4]=P(&bits);set[5]=P(&bits)+4;
        };
        if (p.filter==1) limit(0);
        if (p.filter==2 || p.filter==3) limit(0x28);
        if (p.filter==4) limit(0x58);
        if (p.filter==5) limit(0x58+4*0x28);
        info[0][0x50/4]=p.weaponLayer;
        info[0][0x12c/4]=p.enabled;
        std::memcpy(info[0]+0x120/4,&p.min,4);
        std::memcpy(info[0]+0x124/4,&p.max,4);
        info[1][0x50/4]=31;
        info[1][0x12c/4]=1;
        info[1][0x124/4]=0x41200000;
        for (U to:{0u,units[1].Address(),units[2].Address()})
            for (bool range:{false,true})
                Show(Call(0xab74b0,{0,0,0,0,0,units[0].Address()},{to,range})&255);
        Word(list)=original[0];Word(list+4)=original[1];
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
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::fighters);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Attacks<worldselect::Check>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
