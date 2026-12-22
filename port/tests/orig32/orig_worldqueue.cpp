#include "world_view.h"
#include "spatialtree.h"
#include "../worldqueue_fixture.h"

namespace worldselect {
struct QueueDriver : Original {
    using Original::Original;
    void Populate(const QueuePlan& p) {
        script32::State ui;
        U owner[16]{};
        owner[12]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(queueScript)) std::abort();
        U tree=view.Address()+0x68;
        Call(0x532a30,{},{tree});
        Call(0x532bf0,{0,256,0,0,tree},{256});
        for (U i=Word(tree+4);i!=Word(tree+8);i+=4)
            if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
        U entries[3][2]{};
        for (U i=0;i<3;++i) {
            auto* point=p.plan.units[i].position;
            tree::Box bounds{{point[0],0,point[2]},{point[0]+1,3,point[2]+1}};
            Call(0x532830,{0x100,units[i].Address(),0,0,P(entries[i])},{tree,P(&bounds)});
            units[i].data[0x24c/4]=p.skip[i]?32:0;
        }
        for (U j=0;j<5;++j) {
            U bp=Call(0x5b6f60,{0,view.data[0x30/4]},{j});
            *reinterpret_cast<unsigned char*>(bp+0x2d6)=p.Air(j);
            *reinterpret_cast<float*>(bp+0x334)=p.AirSpeed(j);
            *reinterpret_cast<float*>(bp+0x760)=p.Speed(j);
        }
        for (U j=0;j<4;++j)
            Call(0xaa7030,{0,0,0,0,0,commands[j]},{3,units[p.Member(j)].Address()});
        if (p.n%3) Call(0xaa7030,{0,0,0,0,0,commands[1]},{3,units[(p.Member(1)+1)%3].Address()});
        if (p.EntityTarget()) {
            U target[6]{};
            Call(0xa239b0,{P(target),units[1].Address()});
            Call(0xaa72e0,{},{commands[1],4,P(target)});
            Call(0x659980,{0,P(target)});
        }
        U data[0xfe4/4]{},dummy=0,graph=P(data);
        data[0xf1c/4]=view.Address();
        data[0xf20/4]=view.data[0x414/4];
        Call(0xa2a590,{},{graph+0xf28,P(&dummy)});
        Call(0xa2a590,{},{graph+0xf54,P(&dummy)});
        Call(0xa2a7c0,{},{graph+0xf80,P(&dummy)});
        Call(0xa2aa20,{},{graph+0xfac,P(&dummy)});
        U head=data[0xfdc/4]=Call(0xa2d900);
        Word(head)=Word(head+4)=Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x25)=1;
        view.data[0x420/4]=graph;
        for (U i=0;i<46;++i) data[1+i*21]=1; // one borrowed sheet for every line
        Word(0x1526808)=U(p.Limit());
        Call(0xa23c60,{},{P(ui.wrapper),1});
        for (U phase=0;phase<2;++phase) {
            view.data[0x51c/4]=!phase && p.target<3?units[p.target].Address()+8:0;
            view.data[0x524/4]=phase?~0u:p.hover;
            Call(0xa260d0,{0,graph});
            Call(0xa265f0,{},{graph});
            Show(data[0xfe0/4]);
            for (U group=Word(head);group!=head;Call(0xa2cba0,{0,0,P(&group)})) {
                if (Word(group+12)!=1) std::abort();
                Show((Word(group+28)-Word(group+24))/4);
                for (U it=Word(group+24);it!=Word(group+28);it+=4) {
                    U edge=Word(it);
                    Show(Word(Word(edge+8)));Show(Word(Word(edge+12)));
                }
            }
            auto lookup=[&](U table,U cmd) {
                U head=Word(table+8);
                for (U it=Word(head);it!=head;it=Word(it))
                    if (Word(it+8)==cmd) return it+16;
                return U(0);
            };
            for (U i=0;i<8;++i) {
                U node=lookup(graph+(i<4?0xf54:0xf28),commands[i%4]);
                Show(node!=0);
                if (!node) continue;
                Show(Word(node));
                Point(reinterpret_cast<float*>(node+12));Show(Word(node+24));
                Show((Word(node+28)>>8)&255);
                Point(reinterpret_cast<float*>(node+0x34));
                Point(reinterpret_cast<float*>(node+0x28));Show(Word(node+0x40));
                Show((Word(node+0x4c)-Word(node+0x48))/4);
                Show((Word(node+0x64)-Word(node+0x60))/4);
                Show((Word(node+0x50)-Word(node+0x48))/4);
                Show((Word(node+0x68)-Word(node+0x60))/4);
                Show(Word(node+0x48)==Word(node+0x54));
                Show(Word(node+0x60)==Word(node+0x6c));
                Show(Word(node+0x20)!=0);
                for (U it=Word(node+0x60);it!=Word(node+0x64);it+=4) {
                    U edge=Word(it);
                    if (Word(edge+8)!=node) std::abort();
                    Show(Word(Word(edge+12)));Show(Word(edge));Show(Word(edge+4));
                    Show(Word(edge+0x18)&255);
                    Show(Word(edge+0x10));Show(Word(edge+0x14));
                    Show(Call(0xa266a0,{},{edge}));
                }
            }
        }
        Call(0xa24120,{},{graph});
        if (ui.Top()) std::abort();
        Text(blueprint32::Result(ui).c_str());
        for (auto& entry:entries) Call(0x5328a0,{P(entry)});
        Call(0x532ae0,{},{tree});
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
        bind32::EntitiesSession catalog(worldselect::queueRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        Call(0x108a3b0);
        worldselect::QueueCases<worldselect::QueueDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
