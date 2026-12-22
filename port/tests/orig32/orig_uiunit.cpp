#include "console.h"
#include "user_selection.h"
#include "../uiunit_fixture.h"

namespace uiunit {
using bvser32::Word;
struct Original {
    U slots[18]{},manager=P(slots),send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db{0};
    orders32::Unit units[3];
    orders32::SelectionView view{db,driver};
    U controller[16]{},enemy[0x220/4]{},armies[2]{P(view.army),P(enemy)};
    U other[4]{0,0,0,P(reinterpret_cast<void*>(NotUnit))};
    script32::State ui;
    static U __thiscall NotUnit(U) { return 0; }
    static void __thiscall Broadcast(U,U* msg) {
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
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
        driver.memory[0xc8/4]=~0u;
        view.data[0x28/4]=controller[12]=Word(0x18ca654)=P(ui.wrapper);
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca5cc)=p.State();
        view.data[0x530/4]=p.Debug();
        view.data[0x4c8/4]=1;
        view.data[0x408/4]=P(armies);
        view.data[0x40c/4]=P(armies+2);
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.Init(12+j+p.i);
            if (p.Other() && !j) u.data[0]=P(other);
            stats32::Init(*reinterpret_cast<stats32::Text*>(u.data+0x2a0/4),p.Name());
            if (j<p.Count() || (j==2 && p.i%5==2)) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{view.Address()+0x4cc,u.Address()});
                if (j==2) {
                    U link=u.data[2];
                    u.data[2]=0;
                    Word(link)=Word(link+4)=0;
                }
            }
        }
        if (!p.Active()) Word(0x18ca63c)=0;
    }
    ~Original() {
        for (auto& u:units) Call(0x4034a0,{0,u.Address()+0x2a0});
        Word(0x18ca5cc)=Word(0x18ca5d0)=Word(0x18ca654)=0;
    }
    void Execute(const char* command) { console32::ExecuteCommand(command); Check(!ui.Top()); }
    int Focus() const { return int(driver.memory[0xc8/4]); }
    void End() {
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        std::printf(" <%s>",reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
        Call(0x426690,{},{ui.Get(),1});
    }
};
} // namespace uiunit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    clients::Init();
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    using bvser32::Word;
    uiunit::U block=Word(Word(Word(0xa3d886)+1)+16),entry=Word(block+16);
    uiunit::Check(Word(block+12)==1 && Word(entry+12)==0xa3d9dc && Call(0xa3d9dc)==0xa3d9cb);
    uiunit::Check(!std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    for (auto cmd:uiunit::commands) Call(cmd.init);
    console32::Handler handler{0,[](uiunit::U,const char* s){uiunit::Message(s);}};
    handler.Add();
    int result=uiunit::Run<uiunit::Original>(argc>1?std::atoi(argv[1]):512);
    handler.Remove();
    for (auto cmd:uiunit::commands) {
        Call(cmd.exit);
        uiunit::Check(!console32::FindCommand(cmd.name));
    }
    console32::FinishCommands();
    return result;
}
