#include "world_view.h"
#include "../commanddraw_fixture.h"
#include "shape_batch.h"

namespace worldselect {
struct HitDriver : Original {
    using Original::Original;
    static U* __cdecl Solid(U* out,U color) {
        if (color!=0xff30f030) std::abort();
        out[0]=2;out[1]=0;
        return out;
    }
    static void __stdcall SetTexture(U* ref) { Show(*ref); }
    void Hit(const HitPlan& p) {
        DrawPlan a(p.n);
        shapes::Session batch;
        U graph[0xfe4/4]{};
        graph[0xf1c/4]=view.Address();
        U* s=graph+1+21*p.plan.types[0];
        s[2]=floats::Bits(a.ratio);s[3]=floats::Bits(a.rate);
        std::memcpy(s+4,a.line,12);std::memcpy(s+7,a.power,12);
        std::memcpy(s+10,a.node,12);std::memcpy(s+13,a.size,12);
        s[17]=a.texture?1:0;
        U nodes[2][0x70/4]{};
        for (U i=0;i<2;++i) {
            std::memcpy(nodes[i]+3,a.position[i],16);
            std::memcpy(nodes[i]+10,a.tangent[i],12);
        }
        U dest=P(nodes[1]);
        Word(dest+0x40)=floats::Bits(a.extent);
        if (a.live) Word(dest+4)=commands[0];
        Call(0xaa7030,{0,0,0,0,0,commands[0]},{3,units[a.member].Address()});
        view.data[0x51c/4]=a.cursor<3?units[a.cursor].Address()+8:0;
        view.data[0x524/4]=a.hover;
        Word(0x15267f8)=a.segments;
        Word(0x15267fc)=floats::Bits(a.smooth);
        Word(0x1526814)=floats::Bits(a.scale);
        Word(0x152680c)=floats::Bits(7.f);
        Word(0x1526810)=floats::Bits(100.f);
        U camera[0x580/4]{};
        std::memcpy(camera+0x544/4,p.pixel,16);
        U edge[]{0,floats::Bits(a.width),a.from?P(nodes[0]):0,a.to?dest:0,0,0,U(a.highlighted)};
        Show(Call(0xa28030,{dest},{P(graph)})&255);
        Show(Call(0xa27f80,{},{P(graph),dest})&255);
        auto result=[&] {
            DrawResult(batch.vertices.size(),batch.indices.size(),batch.vertices.start,batch.indices.start);
            batch.Clear();
        };
        Call(0xa28690,{0,P(camera)},{P(graph),P(&batch),U(a.tick),floats::Bits(a.fraction),P(edge),U(a.glow)});
        result();
        Call(0xa28070,{},{P(graph),P(camera),P(&batch),dest});
        result();
        view.data[0x51c/4]=0;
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
    for (std::uint32_t start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        Call(0x108a3b0);
        shapes::InitShapes();
        HookJump(0x43a9d0,(void*)worldselect::HitDriver::SetTexture);
        HookJump(0x44d3d0,(void*)worldselect::HitDriver::Solid);
        worldselect::HitCases<worldselect::HitDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
