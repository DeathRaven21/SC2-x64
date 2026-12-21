#include "rule_entities.h"
#include "user_order.h"
#include "../userlua_fixture.h"

namespace userlua {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    U send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db;
    orders32::Unit units[3];
    orders32::View view{db,driver};
    usercmd32::Queue q[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),usercmd32::Queue(units[2].Address())};
    orders32::Selection selected;
    script32::State ui;
    static void __cdecl Observe(U list) {
        Show(0xc01);
        for (U p=Word(list);p<Word(list+4);p+=4) Show(Word(Word(p)+0x1a8));
    }
    Original(U rules,U i) : db(i%17) {
        driver.Set(i+1,0,1);
        Call(0x7f0970,{P(send),P(&manager)});
        view.data[0x30/4]=rules;
        view.data[0x4c0/4]=i%7==3?~0u:0;
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.Init(12+j);
            unit.data[0xc/4]=view.Address();
            unit.data[0x1ac/4]=Call(0x5b6f60,{0,rules},{j%2});
            clients::Byte(unit.Address()+0x15d)=j==2 && i%2;
            unit.data[0x680/4]=q[j].Address();
            if (i%5!=j+1) selected.Append(unit.Address());
        }
        std::memcpy(view.data+0x4cc/4,selected.data,sizeof selected.data);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    }
    void Submit(const char* script) {
        view.flag=0;
        Verify(!ui.Run(script));
        Show(view.flag);Show(Word(db.Address()+0xcbc));
        for (auto& queue:q) {
            U v=queue.Commands();
            Show((Word(v+4)-Word(v))/8);
            Show(queue.Last()?Word(queue.Last()+0xb0):~0u);
        }
    }
};
} // namespace userlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);Call(0xa40590);Call(0xa40ae0);
    HookJump(0xa3d350,reinterpret_cast<void*>(userlua::Original::Observe));
    {
        bind32::EntitiesSession catalog(userlua::records);
        catalog.Publish();
        userlua::Run<userlua::Original>(catalog.rules,argc>1?std::atoi(argv[1]):64);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
}
