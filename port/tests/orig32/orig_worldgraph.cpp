#include "world_view.h"
#include "../worldgraph_fixture.h"

namespace worldselect {
struct HitDriver : Original {
    using Original::Original;
    void Hit(const HitPlan& p) {
        script32::State ui;
        U owner[16]{};
        owner[12]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(waypointScript)) std::abort();
        auto params=[&] {
            Call(0xa24730);
            for (U i=0;i<9;++i) Show(Word(0x15267f8+4*i));
        };
        params();
        Call(0xa23c60,{},{P(ui.wrapper),1});
        if (ui.Run(updateScript)) std::abort();
        params();
        if (ui.Run(clearScript)) std::abort();
        params();
        U camera[0x580/4]{};
        std::memcpy(camera+0x9c/4,p.matrix,64);
        std::memcpy(camera+0x544/4,p.pixel,16);
        std::memcpy(camera+0x554/4,p.viewport,16);
        camera[0x360/4]=P(p.clip);
        camera[0x364/4]=P(p.clip)+16*p.clips;
        U graph[0xfe4/4]{},dummy=0;
        graph[0xf1c/4]=view.Address();
        graph[0xf20/4]=view.data[0x414/4];
        U table=P(graph)+0xf28;
        Call(0xa2a590,{},{table,P(&dummy)});
        auto pick=[&](float x,float y) {
            const float point[]{x,y};
            U out=0x23456789;
            if (Call(0xa29390,{},{P(graph),P(&out),P(camera),P(point)})!=P(&out)) std::abort();
            return out;
        };
        Show(pick(0,0));
        for (auto cmd:commands) {
            U node=Call(0xa29c90,{0,P(&cmd),table});
            Word(node+4)=cmd;
            Word(node+8)=Word(cmd);
            Word(cmd)=node+4;
        }
        // Pointer keys differ across architectures. Supply the same sequence
        // of candidate distances, ids and memberships in traversal order.
        U j=0;
        for (U head=Word(table+8),it=Word(head);it!=head;it=Word(it),++j) {
            U node=it+16,cmd=Word(node+4);
            Word(node)=j+42;
            p.Data(j,reinterpret_cast<float*>(node+12));
            *reinterpret_cast<float*>(node+0x40)=p.Size(j);
            U center[3]{};
            Call(0xa23be0,{P(center),node});
            for (auto b:center) Show(b);
            Call(0xaa7030,{0,0,0,0,0,cmd},{3,units[j==1 && p.selected?0:2].Address()});
        }
        if (j!=4) std::abort();
        p.Query(pick);
        Call(0xa23c60,{},{P(ui.wrapper),0});
        if (ui.Top()) std::abort();
        Text(blueprint32::Result(ui).c_str());
        Call(0xa29d80,{0,0,0,0,table});
        Word(0x18ca5d0)=0;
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
        worldselect::HitCases<worldselect::HitDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
