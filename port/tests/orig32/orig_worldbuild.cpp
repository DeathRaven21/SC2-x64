#include "world_view.h"
#include "../worldbuild_fixture.h"

namespace worldselect {
struct Builder : Original {
    using Original::Original;
    static void __cdecl Observe(U vec) {
        U clear,order;
        asm volatile("" : "=c"(clear),"=d"(order));
        Show(0xc01);Show(Word(order+0xc));Show(clear&255);
        for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
    }
    // The query still traverses the original spatial collection. Only
    // provide a single indexed unit at its child-query boundary.
    static void __thiscall Query(Builder* self,U flags,const float* box,U* list) {
        Show(flags);Point(box);Point(box+3);
        Word(list[1])=self->units[2].Address();
        list[1]+=4;
    }
    static void Register() {
        HookJump(0xa3d350,reinterpret_cast<void*>(Observe));
        HookJump(0x5349b0,reinterpret_cast<void*>(Query));
    }
    void Build(const BuildPlan& e,const std::uint16_t* samples,const unsigned char* water) {
        U surface[4]{side|(side<<16),area,0,P(water)};
        U grids[5]{0,P(cost),0,0,P(surface)};
        U holders[5]{0,P(grids+1),0,0,P(grids+4)};
        catalog[3]=P(holders);catalog[4]=P(holders+5);
        *reinterpret_cast<unsigned char*>(0x18ca50d)=e.waterChecks;
        U field[]{P(samples),side+1,side+1};
        U terrain[0x1540/4]{P(field),0,0,0,side,side};
        terrain[0x1534/4]=e.water;
        terrain[0x1538/4]=0x41000000;
        view.inner[1]=P(terrain);
        U resources[5]{},mass[]{21,17,23,19};
        Call(0x5e88c0,{},{P(resources)});
        if (e.deposit) Call(0x5e89d0,{0,P(resources)},{1,P(mass)});
        view.data[0x440/4]=P(resources);
        view.army[0x18c/4]=e.allowWater?0x100:0;
        U node=P(this);
        view.data[0x6c/4]=P(&node);view.data[0x70/4]=P(&node)+4;
        U bp=Word(commands[2]+0xcc);
        auto footprint=[&](U b) {
            Word(b+0xdc)=0xf0202;
            Word(b+0xe4)=0xc2480000;
            Word(b+0xe8)=0x42480000;
            std::memset(reinterpret_cast<void*>(b+0x784),0,16);
            std::memcpy(reinterpret_cast<void*>(b+0x528),&e.limit,4);
        };
        footprint(bp);
        for (auto& u:units) footprint(u.data[0x1ac/4]);
        Word(bp+0x7ac)=e.layers;Word(bp+0x7b0)=e.mass?2:0;
        *reinterpret_cast<unsigned char*>(bp+0x7c3)=e.overrideWater;
        units[2].data[0x698/4]=e.flags;
        units[2].data[0x15c/4]=e.underway;
        float point[]{e.point[0],e.point[2]};
        Show(Call(0xab8470,{},{view.Address(),bp,P(point)})&255);
        for (U ignore:{0u,commands[2]}) {
            U site[4]{};
            Show(Call(0xab8720,{0,bp},{view.Address(),P(point),P(site),ignore})&255);
            for (U v:site) Show(v);
        }
        view.data[0x530/4]=e.enable?0x100:0;
        U event[32]{3,0,bp};
        event[0x54/4]=e.underway || e.pending;
        std::memcpy(event+4,e.point,12);
        Call(0xc24600,{},{P(event),view.Address(),0});
        Show(view.flag);
        Call(0x5e8900,{0,P(resources)});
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
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Builder::Register();
        worldselect::DispatchBuild<worldselect::Builder>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
