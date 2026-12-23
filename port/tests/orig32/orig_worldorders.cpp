#include "world_view.h"
#include "../worldorders_fixture.h"

namespace worldselect {
struct Inputs : Original {
    using Original::Original;
    static inline U sound[8]{};
    static inline bool reverse=false;
    static void __thiscall Play(void*,U* name) {
        Text(reinterpret_cast<const char*>(name[1]));
    }
    static void __cdecl Observe(U vec) {
        Show(0xc01);
        for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
    }
    static void __cdecl End() { Show(0xe0d); }
    static U __cdecl Option(const char* key,U) {
        return !std::strcmp(key,"/reverserightclickmode") && reverse;
    }
    static void Register() {
        sound[7]=P(reinterpret_cast<void*>(Play));
        Word(0x18f0c20)=P(sound);
        HookJump(0xa3d350,reinterpret_cast<void*>(Observe));
        HookJump(0xa3c9b0,reinterpret_cast<void*>(End));
        HookJump(0x41f790,reinterpret_cast<void*>(Option));
    }
    void Read(usercmd32::Queue& queue) {
        U v=queue.Commands();
        Show((Word(v+4)-Word(v))/8);
        for (U i=Word(v);i<Word(v+4);i+=8) {
            auto cmd=Word(i);
            Show(Word(cmd+0xb0));Show(Call(0xaa6880,{0,0,0,0,0,cmd}));
        }
    }
    void Dispatch(const Event& e,std::uint16_t* samples,script32::State& ui) {
        Show(Call(0xa214e0,{e.action}));
        U field[]{P(samples),side+1,side+1};
        U terrain[0x1540/4]{P(field),0,0,0,side,side};
        terrain[0x1534/4]=e.water;
        terrain[0x1538/4]=0x41000000;
        view.inner[1]=P(terrain);
        U cargo=view.Address()+0xfc;
        Call(0x9c5d40,{0,0,0,0,cargo});
        Call(0x9c5d40,{0,0,0,0,P(formation)});
        for (U i=0;i<3;++i) {
            if (!(e.cargo&(1u<<i))) continue;
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{cargo,units[i].Address()});
        }
        if (e.expired) {
            // The iterator sees the null link left by an expired entity.
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{cargo,0});
        }
        view.data[0x4c0/4]=e.observer?~0u:0;
        formation[3]=e.dragging;
        formation[0x38/4]=0x456;
        std::memcpy(formation+0x44/4,e.formation,sizeof(e.formation));
        controller[0x8e0/4]=0x100;
        Word(0x18f3b28)=e.hasWorld?P(controller):0;
        Word(0x18ca540)=e.controller;
        reverse=e.reverse;
        U info[0x130/4]{};
        if ((e.action==4 || e.secondAction==4) && e.replaceLast) {
            info[0x50/4]=31;info[0x12c/4]=1;info[0x124/4]=0x43000000;
            for (auto& unit:units) {
                unit.data[0x124/4]=1;unit.data[0x3a8/4]=P(info);
                unit.data[0x3ac/4]=P(info)+sizeof(info);
            }
        }
        U event[32]{e.kind,e.action};
        std::memcpy(event+4,e.position,12);
        std::memcpy(event+10,e.feedback,12);
        event[0x54/4]=e.modifiers;
        event[0x58/4]=e.id;
        if (e.target>=0) {
            auto& u=units[e.target];
            u.data[0x1b8/4]=e.hidden?0x100:0;
            u.data[0x15c/4]|=e.underConstruction;
            if ((Call(0xaab0e0,{0,u.Address()})&255)!=e.underConstruction) std::abort();
            u.data[0x668/4]=e.load?0x200:0;
            if (e.neutral) {
                u.data[0x1a8/4]|=0xff00000u;
                map.nodes[e.target].key=u.data[0x1a8/4];
            }
            u.data[0x180/4]=e.neutral?0:P(view.army);
            event[7]=u.Address()+8;
            event[8]=u.data[2];
            u.data[2]=P(event+7);
        }
        if (e.secondAction) {
            controller[0x178/4]=e.input;
            controller[0x188/4]=e.secondInput;
            U *first=controller+0x1b8/4,*second=controller+0x338/4;
            for (auto* out:{first,second}) Call(0xa1f6a0,{0,0,0,0,P(out),P(event)});
            second[1]=e.secondAction;
            second[4]=0x41d40000; // 26.5
            second[0x54/4]^=1;
            Call(0xc22280,{},{P(controller)});
            for (auto* out:{first,second}) Call(0x9f1f60,{0,P(out)});
        } else Call(0xc24600,{},{P(event),view.Address(),e.replaceLast});
        auto feedback=blueprint32::Result(ui);
        if (!feedback.empty()) {
            Text(feedback.c_str());
            if (ui.Run("result=''")) std::abort();
        }
        Call(0x659980,{0,P(event+6)});
        Word(0x18f3b28)=0;
        if (e.expired) Show(Word(cargo+8));
        Show(view.flag);
        Show(formation[3]&255);
        Show(formation[0x38/4]);
        for (U i=0;i<6;++i) Show(formation[0x44/4+i]);
        Call(0x9c2560,{P(formation)});
        Call(0x9c2560,{cargo});
        for (U i=0;i<3;++i) { Read(q[i]);Read(f[i]); }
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
        worldselect::Inputs::Register();
        script32::State ui;
        if (ui.Run(worldcursor::setup)) return 3;
        std::uint32_t owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        bvser32::Word(0x18ca5d0)=P(owner);
        worldselect::DispatchOrders<worldselect::Inputs>(catalog.rules,argc>1?std::atoi(argv[1]):512,ui);
        bvser32::Word(0x18ca5d0)=0;
    }
    entitytest::Shutdown();
}
