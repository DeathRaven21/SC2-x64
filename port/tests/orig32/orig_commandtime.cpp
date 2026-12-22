#include "world_view.h"
#include "../commandtime_fixture.h"

namespace worldselect {
struct TimeDriver : Original {
    using Original::Original;
    void Compare(const TimePlan& p,script32::State& ui) {
        U owner[16]{},graph[0xfe4/4]{};
        owner[12]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        graph[0xf1c/4]=view.Address();
        view.data[0x474/4]=p.tick;
        blueprint32::Run(ui,"result='' mode="+std::to_string(p.Mode()));
        const char* names[]{"u0","u1","u2"};
        for (U j=0;j<3;++j) {
            U* data=units[j].data;
            blueprint32::Get(P(ui.wrapper),data+0x1e8/4,names[j]);
            data[0x2fc/4]=p.Project(j);
            *reinterpret_cast<float*>(data+0x64/4)=p.Health(j);
            *reinterpret_cast<float*>(data+0x68/4)=p.MaxHealth(j);
        }
        U nodes[5][0x74/4]{},edges[8][7]{},links[5][3]{},counts[5]{},used=0;
        for (U i=0;i<5;++i) {
            U* node=nodes[i];
            Call(0xa23b20,{P(node)});
            if (i<4) {
                U bp=Word(commands[i]+0xcc);
                *reinterpret_cast<float*>(bp+0x760)=p.Speed(i);
                if (!p.Blueprint(i)) Word(commands[i]+0xcc)=0;
                for (U j=0;j<3;++j)
                    if (p.Member(i,j)) Call(0xaa7030,{0,0,0,0,0,commands[i]},{3,units[j].Address()});
                node[1]=commands[i];
                std::memcpy(node+3,p.plan.target[i],12);
            }
            node[6]=0x3f800000;
            node[0x44/4]=p.Cached(i);
            Show(Call(0xa26950,{},{P(graph),P(node)}));
        }
        p.Connections([&](U a,U b) {
            U* edge=edges[used++];
            edge[2]=a<5?P(nodes[a]):0;
            edge[3]=P(nodes[b]);
            links[b][counts[b]++]=P(edge);
            nodes[b][0x48/4]=P(links[b]);
            nodes[b][0x4c/4]=P(links[b]+counts[b]);
        });
        for (U root:{3u,2u,1u,0u,3u}) {
            Call(0xa26d40,{0,P(graph)},{P(nodes[root])});
            for (auto& node:nodes) Show(node[0x44/4]);
        }
        for (auto& unit:units) blueprint32::Release(unit.data+0x1e8/4);
        if (ui.Top()) std::abort();
        Text(blueprint32::Result(ui).c_str());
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
        bind32::EntitiesSession catalog(worldselect::timingRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        Call(0x108a3b0);
        script32::State ui;
        blueprint32::Run(ui,worldselect::timingScript);
        worldselect::TimeCases<worldselect::TimeDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512,ui);
    }
    entitytest::Shutdown();
}
