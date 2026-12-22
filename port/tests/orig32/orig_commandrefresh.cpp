#include "world_view.h"
#include "unit_command.h"
#include "spatialtree.h"
#include "../commandrefresh_fixture.h"

namespace worldselect {
static U* __cdecl Font(U* out,const char* name) {
    if (std::strcmp(name,"Andale Mono")) std::abort();
    *out=0;
    return out;
}
struct UpdateDriver : Original {
    using Original::Original;
    void Populate(const UpdatePlan& p) {
        script32::State ui;
        U owner[16]{};
        owner[12]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(updateGraphScript)) std::abort();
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
        U data[0xfe4/4]{},graph=P(data);
        view.data[0x474/4]=p.tick;
        view.data[0x524/4]=p.hover;
        if (Call(0xa23db0,{0,view.Address()},{graph})!=graph) std::abort();
        view.data[0x420/4]=graph;
        auto find=[&](U i) {
            U head=data[0xf30/4];
            for (U it=Word(head);it!=head;it=Word(it))
                if (Word(it+8)==commands[i]) return it+16;
            return U(0);
        };
        auto check=[&] {
            Show(data[0]&255);
            Show(data[0xfe0/4]);
            for (U i=0;i<4;++i) {
                U node=find(i);
                Show(node!=0);
                if (!node) continue;
                U cmd=Word(node+4),id=~0u;
                for (U j=0;j<4;++j) if (cmd==commands[j]) id=j;
                Show(Word(node));Show(id);
                Point(reinterpret_cast<float*>(node+12));
                Show(Word(node+24));Show(Word(node+28)&255);Show(Word(node+0x44));
                Show((Word(node+0x4c)-Word(node+0x48))/4);
                Show((Word(node+0x64)-Word(node+0x60))/4);
            }
        };
        check();
        U drag=find(p.Drag());
        if (drag) *reinterpret_cast<unsigned char*>(drag+28)=1;
        U target[6]{2};
        std::memcpy(target+3,p.point,12);
        Call(0xaa72e0,{},{commands[p.Edited()],5,P(target)});
        view.data[0x474/4]+=9;
        Call(0xa28d40,{},{graph});
        check();
        if (drag) *reinterpret_cast<unsigned char*>(drag+28)=0;
        units[0].data[0x24c/4]^=32;
        Call(0xa8c140,{view.Address()});
        Show(data[0]&255);
        Call(0xa28d40,{},{graph});
        check();
        for (U phase=0;phase<3;++phase) {
            for (U i=0;i<4;++i) if (U node=find(i))
                Word(node)=phase==1?~0u:42+(i+phase+1)%4;
            Call(0xa28d40,{},{graph});
            check();
        }
        view.data[0x420/4]=0;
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
    cmd32::RegisterCommand();
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    Call(0x1065f10);
    HookJump(0x429430,reinterpret_cast<void*>(worldselect::Font));
    {
        bind32::EntitiesSession catalog(worldselect::queueRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        Call(0x108a3b0);
        worldselect::UpdateCases<worldselect::UpdateDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    cmd32::ReleaseCommand();
    entitytest::Shutdown();
}
