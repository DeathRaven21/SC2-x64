#include "world_view.h"
#include "../cursororder_fixture.h"

namespace worldselect {
static U current;
// Supply only the Maui script-object lookup. All queries, including
// pathability and the current order, run on the original controller.
static U __cdecl Controller() { return current; }

struct CursorQuery : Original {
    using Original::Original;
    void Probe(const Context& p) {
        script32::State ui;
        U host[16]{},focus[18]{};
        host[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(host);
        Word(0x18ca654)=P(ui.wrapper);
        view.data[0x28/4]=P(ui.wrapper);
        CheckContext(!ui.Run(script) && !ui.Run(p.init.c_str()));
        current=P(controller);
        U args[2]{0,0x139043c};
        Word(0x16875a0)=p.ignore?2:1;
        Word(0x16875a4)=P(args);
        Word(0x18ca548)=p.capture?P(focus):0;
        Word(0x18f33d0)=p.spacing?P(focus):0;
        focus[0x44/4]=p.repair?P(focus):0;
        controller[0x854/4]=p.damage;
        U other[3]{1,2,3};
        U armies[]{P(view.army),P(other),P(other+1),P(other+2)};
        view.data[0x408/4]=P(armies);
        if (p.relation) {
            U* bits=view.army+(p.relation==1?0xf8:0x118)/4;
            bits[2]=P(bits+6);bits[3]=bits[2]+4;bits[6]=1u<<p.owner;
        }
        if (p.observer) view.data[0x4c0/4]=~0u;
        formation[0x58/4]=p.spacing?0x3f000000:0;
        auto* cursor=view.data+0x50c/4;
        cursor[0]=p.valid;
        cursor[1]=0x41300000;cursor[2]=0x40c00000;cursor[3]=0x41000000;
        cursor[6]=p.hover;
        if (p.target<3) {
            Call(0xab4ff0,{P(cursor+4),units[p.target].Address()});
        }
        for (U i=0;i<3;++i) {
            auto& u=units[i].data;
            U bp=u[0x1ac/4];
            *reinterpret_cast<unsigned char*>(bp+0x2d6)=p.fly[i];
            Word(bp+0x7f8)=4;Word(bp+0x7fc)=p.slots;
            u[0x124/4]=p.layers[i];u[0x60/4]=p.flags[i];
            u[0x15c/4]|=p.building[i];
            u[0x290/4]=p.force[i]?0x100:0;

            *reinterpret_cast<unsigned char*>(bp+0x22c)=p.ignore;
            *reinterpret_cast<unsigned char*>(bp+0x694)=p.env;
            u[0x668/4]=i==2?p.targetMask:p.mask;
            u[0x674/4]=(p.capture?0x100:0)|(p.repair?0x10000:0);
            if (p.attached) u[0x290/4]|=0x10000;
            u[0x248/4]=p.state&64;u[0x24c/4]=p.state&~64u;
            u[0x64/4]=p.damage?0x41200000:0x42480000;u[0x68/4]=0x42480000;
            if (i==p.target) {
                u[0x1a8/4]|=(p.owner==4?255u:p.owner)<<20;
                u[0x180/4]=p.owner<4?armies[p.owner]:0;
            }
        }
        Call(0x500e80,{0x1528284,0,0,0,0,P(ui.wrapper)});
        Call(0x426690,{},{ui.Get(),U(ui.Top())});
        U c=Call(0x5b6f90,{0,view.data[0x30/4]},{P("TRANSPORTATION")});
        U category[5]{};
        Call(0x5cfae0,{0,P(ui.wrapper)},{P(category),c});
        blueprint32::Set(ui.Get(),category,"transport");
        blueprint32::Release(category);
        CheckContext(!ui.Run("actor={}"));
        orders32::Attach(ui,units[0],"actor");
        Call(0x426690,{},{ui.Get(),U(ui.Top())});
        U functions[][7]={
            {0x133b3ac,P("EntityCategoryContains"),P(""),P(""),0,0xaae570},
            {0x133b3ac,P("blueprint"),P(""),P(""),0,0xab9e80},
            {0x133b3ac,P("order"),P(""),P(""),0,0xc29120},
            {0x133b3ac,P("accept"),P(""),P(""),0,0xc292d0},
            {0x133b3ac,P("hover"),P(""),P(""),0,0xc29480},
            {0x133b3ac,P("convert"),P(""),P(""),0,0xc297f0},
            {0x133b3ac,P("canMove"),P(""),P(""),0,0xc289a0},
            {0x133b3ac,P("GetMouseWorldPos"),P(""),P(""),0,0xa41ed0},
            {0x133b3ac,P("UseGamepad"),P(""),P(""),0,0xa4df60},
            {0x133b3ac,P("UICommandsHasFocus"),P(""),P(""),0,0xbcf1e0}
        };
        for (auto& f:functions) Call(0x501450,{0,P(f)},{P(ui.wrapper)});
        CheckContext(!ui.Top());
        CheckContext(!ui.Run("actor.GetBlueprint=blueprint; widget={GetRightMouseButtonOrder=order,GetJoystickAButtonOrder=accept,"
                     "HasHighlightCommand=hover,"
                     "ShowConvertToPatrolCursor=convert,UICheckSelectionPathableState=canMove}"));
        if (ui.Run(cursorScript)) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
        CheckContext(!ui.Top());
        std::printf("%s",blueprint32::Result(ui).c_str());
        CheckContext(Call(0xc29520,{P(ui.wrapper)})==1);
        CheckContext(Call(0xbcf280,{0,P(ui.wrapper)})==1);
        CheckContext(Call(0xa4e010,{},{P(ui.wrapper)})==1);
        U top=Word(ui.Get()+0x20);
        CheckContext(Word(top-4)==U(p.ignore) && Word(top-12)==U(p.capture && p.repair==p.spacing)
                     && Word(top-20)==U(p.hover!=~0u));
        Call(0x426690,{},{ui.Get(),3});
        orders32::Detach(units[0]);
        Call(0xab4ff0,{P(cursor+4),0});
        Word(0x16875a0)=Word(0x16875a4)=Word(0x18ca548)=Word(0x18f33d0)=0;
        Word(0x18ca654)=Word(0x18ca5d0)=0;
        current=0;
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
    Call(0x1066540);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    for (auto ctor:{0xa41ee0,0x1090730,0xa4dfb0,0xc29130,0xc292e0,0xc294c0,0xc29800,0xc289b0,0xaae580,0xab9e90})
        Call(ctor);
    HookJump(0xc2b540,reinterpret_cast<void*>(worldselect::Controller));
    {
        auto data=worldselect::ContextCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Contexts<worldselect::CursorQuery>(catalog.rules,argc>1?std::atoi(argv[1]):1024);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
