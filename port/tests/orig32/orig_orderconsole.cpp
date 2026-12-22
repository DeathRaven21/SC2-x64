#include "rule_entities.h"
#include "user_selection.h"
#include "taskcounts.h"
#include "console.h"
#include "../orderconsole_fixture.h"

namespace orderconsole {
using bvser32::Word;
struct Original {
    U slots[18]{},manager=P(slots),send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db{0};
    orders32::Unit units[3];
    orders32::SelectionView view{db,driver};
    usercmd32::Queue queues[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),
                               usercmd32::Queue(units[2].Address())};
    U callbacks[1]{P(reinterpret_cast<void*>(Change))};
    U listener[3]{P(callbacks),view.Address(),view.Address()};
    U controller[16]{};
    U enemy[0x220/4]{};
    std::uint16_t samples[(width+1)*(height+1)]{};
    U field[3]{P(samples),width+1,height+1};
    U terrain[0x1578/4]{P(field),0,0,0,width,height};
    script32::State ui;
    static void __thiscall Broadcast(U,U* msg) {
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
    static void __thiscall Change(U,U old,U next,U added,U removed) {
        std::printf(" %u%u%u%u",Word(old+8),Word(next+8),Word(added+8),Word(removed+8));
    }
    static void __cdecl Observe(U list) {
        std::printf(" O");
        for (U p=Word(list);p<Word(list+4);p+=4) std::printf("%u",Word(Word(p)+0x1a8));
    }
    explicit Original(const Plan& p) {
        if (!p.i) for (auto cmd:commands) {
            auto* c=console32::FindCommand(cmd.name);
            Check(c);
            std::printf(" %s %s\n",c->name,c->help);
        }
        Check(!ui.Run(setup));
        slots[17]=P(reinterpret_cast<void*>(Broadcast));
        Call(0x7f0970,{P(send),P(&manager)});
        driver.Set(1+p.i,0,1);
        view.data[0]=view.data[1]=P(listener+1);
        view.data[0x4c0/4]=p.Army();
        view.data[0x28/4]=controller[12]=Word(0x18ca654)=P(ui.wrapper);
        Word(0x18ca5d0)=P(controller);
        Fill(samples);
        view.inner[1]=P(terrain);
        terrain[0x1534/4]=p.Water();
        terrain[0x1538/4]=0x41000000;
        float pos[3];
        p.Position(pos);
        std::memcpy(view.data+0x510/4,pos,12);
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.Init(12+j);
            u.data[0xc/4]=view.Address();
            u.data[0x680/4]=queues[j].Address();
            u.data[0x124/4]=p.Layer(j);
            u.data[0x70/4]=0x3f800000;
            float offset=p.Offset(j);
            std::memcpy(u.data+0x5f4/4,&offset,4);
            u.data[0x668/4]=p.Caps(j);
            if ((p.Mask()>>j)&1) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{view.Address()+0x4cc,u.Address()});
            }
        }
        if (!p.Active()) Word(0x18ca63c)=0;
    }
    ~Original() { Word(0x18ca5d0)=Word(0x18ca654)=0; }
    void Execute(const char* command) { console32::ExecuteCommand(command); Check(!ui.Top()); }
    void SetOwners(const Plan& p) {
        for (U j=0;j<3;++j) {
            units[j].data[0x1a8/4]=p.Id(j);
            units[j].data[0x180/4]=j==0?P(view.army):j==1?P(enemy):0;
        }
    }
    void End() {
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        std::printf(" <%s> %u",reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})),view.data[0x4f0/4]);
        Call(0x426690,{},{ui.Get(),1});
        for (auto& q:queues) {
            U v=q.Commands();
            std::printf(" %u",(Word(v+4)-Word(v))/8);
        }
    }
};
} // namespace orderconsole
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0); Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    Call(0x106c0c0); Call(0x106c0a0);
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    HookJump(0xa3d350,reinterpret_cast<void*>(orderconsole::Original::Observe));
    for (auto cmd:orderconsole::commands) Call(cmd.init);
    console32::Handler handler{0,[](orderconsole::U,const char* s){orderconsole::Message(s);}};
    handler.Add();
    int result=orderconsole::Run<orderconsole::Original>(argc>1?std::atoi(argv[1]):512);
    handler.Remove();
    for (auto cmd:orderconsole::commands) {
        Call(cmd.exit);
        orderconsole::Check(!console32::FindCommand(cmd.name));
    }
    console32::FinishCommands();
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
    return result;
}
