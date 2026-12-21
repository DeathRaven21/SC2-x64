#include "world_view.h"
#include "spatialtree.h"
#include "../worldedit_fixture.h"

namespace worldselect {
struct EditDriver : Original {
    using Original::Original;
    static inline U sound[9]{};
    static void __thiscall Pad(U) { Show(0xbad); }
    static U __thiscall Pick(U self,U out,U,U placement) {
        if (placement!=1) std::abort();
        std::memcpy(reinterpret_cast<void*>(out),reinterpret_cast<void*>(Word(self+4)),12);
        return out;
    }
    static void Register() {
        sound[8]=P(reinterpret_cast<void*>(Pad));
        Word(0x18f0c20)=P(sound);
        Call(0x108a3b0);
    }
    void Edit(const EditPlan& e,const std::uint16_t* samples) {
        script32::State ui;
        view.data[0x28/4]=P(ui.wrapper);
        if (ui.Run(dragScript)) std::abort();
        U field[]{P(samples),side+1,side+1};
        U terrain[0x1540/4]{P(field),0,0,0,side,side};
        view.inner[1]=P(terrain);
        U resources[5]{};
        Call(0x5e88c0,{},{P(resources)});
        view.data[0x440/4]=P(resources);
        U db=view.Address()+0x68;
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,256,0,0,db},{256});
        for (U i=Word(db+4);i!=Word(db+8);i+=4)
            if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
        U entries[3][2]{};
        for (U i=0;i<3;++i) {
            auto* p=e.p.units[i].position;
            tree::Box bounds{{p[0],0,p[2]},{p[0]+1,3,p[2]+1}};
            Call(0x532830,{0x100,units[i].Address(),0,0,P(entries[i])},{db,P(&bounds)});
        }
        U cmd=commands[2],bp=Word(cmd+0xcc);
        Word(bp+0xdc)=0xf0202;
        Word(bp+0xe4)=0xc2480000;
        Word(bp+0xe8)=0x42480000;
        std::memset(reinterpret_cast<void*>(bp+0x784),0,16);
        Word(bp+0x7ac)=1;Word(bp+0x7b0)=0;
        view.data[0x530/4]=e.enable?0x100:0;
        Call(0xaa7030,{0,0,0,0,0,cmd},{3,units[0].Address()});
        if (e.entity) {
            U target[6]{};
            Call(0xa239b0,{P(target),units[2].Address()});
            Call(0xaa72e0,{},{cmd,4,P(target)});
            Call(0x659980,{0,P(target)});
        }
        U graph[0xfe4/4]{},dummy=0;
        graph[0xf1c/4]=view.Address();
        graph[0xf20/4]=view.data[0x414/4];
        U table=P(graph)+0xf28;
        Call(0xa2a590,{},{table,P(&dummy)});
        view.data[0x420/4]=P(graph);
        U node=0;
        if (e.tracked) {
            node=Call(0xa29c90,{0,P(&cmd),table});
            Word(node)=44;
            Word(node+4)=cmd;
            Word(node+8)=Word(cmd);
            Word(cmd)=node+4;
        }
        auto sample=[&] {
            if (!node) return;
            Point(reinterpret_cast<const float*>(node+12));
            Show(Word(node+24));Show(Word(node+28)&0xff00ff);
        };
        U cameraSlots[8]{},camera[]{P(cameraSlots),P(e.point)};
        cameraSlots[7]=P(reinterpret_cast<void*>(Pick));
        U event[15]{5,0,0x42480000,0x42c80000,0,0,1,0,e.n&15};
        event[14]=e.pad?2:14;
        Call(0xa238b0,{},{view.Address(),P(event),P(camera),e.id});
        U drag=Call(0x98d560);
        if (!drag || Call(0x98d570)!=1) std::abort();
        sample();
        for (U i=0;i<e.motions;++i) {
            if (e.pad) {
                if (i) Call(0xa23640,{0,0,P(event+2),0,0,drag},{0});
                else Call(0xa236e0,{0,drag},{50,100});
            } else {
                if (i) Call(0xa235f0,{P(event),0,0,0,drag},{0});
                else Call(0xa23680,{0,drag},{P(event)});
            }
            sample();
        }
        camera[1]=P(e.end);
        if (e.abort) Call(0x98d580,{},{0});
        else {
            event[0]=e.pad?16:7;
            Call(0xa23740,{0,drag},{P(event)});
        }
        if (Call(0x98d560) || ui.Top()) std::abort();
        sample();
        U result[6]{},out[5]{};
        Call(0xaa6780,{cmd},{P(result)});
        Call(0xab4e60,{P(out),P(result)});
        Show(out[0]);Show(out[1]);
        if (out[0]==2) Point(reinterpret_cast<const float*>(out+2));
        Call(0x659980,{0,P(result)});
        Text(blueprint32::Result(ui).c_str());
        Call(0xa29d80,{0,0,0,0,table});
        for (auto& entry:entries) Call(0x5328a0,{P(entry)});
        Call(0x532ae0,{},{db});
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
    for (std::uint32_t start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::EditDriver::Register();
        worldselect::EditCases<worldselect::EditDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
