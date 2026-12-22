#include "world_view.h"
#include "../commandlabel_fixture.h"

namespace worldselect {
static void __attribute__((regparm(1),stdcall)) Draw(const float* point,U font,const char* text,U batch,U color) {
    if (!font || batch!=0xcdef1234u || color!=~0u) std::abort();
    Text(text);
    Show(floats::Bits(point[0]));
    Show(floats::Bits(point[1]));
}
struct HitDriver : Original {
    using Original::Original;
    void Hit(const HitPlan& p) {
        LabelPlan a(p.n);
        script32::State ui;
        Word(0x18ca654)=view.data[0x28/4]=P(ui.wrapper);
        if (ui.Run(labelScript) || ui.Run(a.enabled?"enabled=true":"enabled=false")) std::abort();
        U graph[0xfe4/4]{},camera[0x580/4]{},node[0x74/4]{},font[0x58/4]{};
        graph[0xf1c/4]=view.Address();
        graph[0xf24/4]=P(font);
        font[0x1c/4]=floats::Bits(a.descent);
        std::memcpy(graph+1+21*p.plan.types[0]+13,a.size,12);
        std::memcpy(camera+0x9c/4,p.matrix,64);
        std::memcpy(camera+0x534/4,p.pixel,16);
        std::memcpy(camera+0x554/4,p.viewport,16);
        std::memcpy(node+3,a.position[1],16);
        node[0x40/4]=floats::Bits(a.extent);
        node[0x44/4]=a.when;
        if (a.live) node[1]=commands[0];
        Call(0xaa7030,{0,0,0,0,0,commands[0]},{3,units[a.member].Address()});
        view.data[0x51c/4]=a.cursor<3?units[a.cursor].Address()+8:0;
        view.data[0x524/4]=a.hover;
        view.data[0x474/4]=a.now;
        Word(0x1526804)=floats::Bits(a.limit);
        Call(0xa283c0,{},{P(graph),P(camera),0xcdef1234u,P(node)});
        view.data[0x51c/4]=Word(0x18ca654)=0;
        if (ui.Top()) std::abort();
        Text(blueprint32::Result(ui).c_str());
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
        HookJump(0x42a5c0,(void*)worldselect::Draw);
        worldselect::HitCases<worldselect::HitDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
