#include "rule_entities.h"
#include "user_selection.h"
#include "taskcounts.h"
#include "../userselection_fixture.h"

namespace userselection {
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
    unitmap32::DB<3> map;
    orders32::SelectionView view{db,driver};
    U callbacks[1]{P(reinterpret_cast<void*>(&Change))};
    U listener[3]{P(callbacks),view.Address(),view.Address()};
    usercmd32::Queue q[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),
                          usercmd32::Queue(units[2].Address())};
    script32::State ui;
    static inline bool allow=true;
    static void __thiscall Change(U,U old,U next,U added,U removed) {
        for (auto p:{old,next,added,removed}) Show(Word(p+8));
    }
    static bool __cdecl Changing(U end) { Show(end&255);return allow; }
    static void __cdecl End() { Show(0xe0); }
    static void __cdecl Observe(U list) {
        Show(0xc01);
        for (U p=Word(list);p<Word(list+4);p+=4) Show(Word(Word(p)+0x1a8));
    }
    Original(U rules,const Plan& p) : db(p.index%17) {
        driver.Set(p.index+1,0,1);
        Call(0x7f0970,{P(send),P(&manager)});
        view.data[0x30/4]=rules;
        view.data[0x4c0/4]=p.observer?~0u:0;
        view.data[0]=view.data[1]=P(listener+1);
        view.data[0x60/4]=P(map.head);
        view.data[0x64/4]=3;
        allow=p.index%3!=0;
        Word(0x18ca648)=P(reinterpret_cast<void*>(&Changing));
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Verify(!ui.Run(script));
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.Init(12+j);
            unit.data[0xc/4]=view.Address();
            unit.data[0x1ac/4]=Call(0x5b6f60,{0,rules},{j==2?p.kind:j});
            unit.data[0x680/4]=q[j].Address();
            map.nodes[j].key=12+j;
            map.nodes[j].value=unit.Address();
            orders32::Attach(ui,unit,j==0?"a":j==1?"b":"c");
        }
        orders32::Unit expired;
        expired.Init(15);
        orders32::Attach(ui,expired,"expired");
        orders32::Detach(expired);

        U object=units[0].Address(),scriptObject=object+0x1c8,ref[2]{};
        U type=Call(0xab50c0,{0,scriptObject});
        Call(0xab50e0,{0,scriptObject},{P(ref)});
        Verify(type==0x18f1638 && ref[0]==object && ref[1]==type);
        Verify(Word(type+8)==0x6c0 && !std::strcmp("UserUnit",reinterpret_cast<char*>(Call(0xab5610))));
        U base=Word(type+0x2c);
        Verify(Word(type+0x30)-base==40 && Word(base+8)==0x1c8 && Word(base+28)==0x1c0);
        units[2].data[0xb0/4]=p.parent;
        clients::Byte(units[2].Address()+0x15d)=p.dead;
        clients::Byte(units[2].Address()+0x292)=p.carried;
        units[2].data[0x288/4]=p.movement;
        units[2].data[0x24c/4]=p.disabled?4:0;
    }
    ~Original() {
        Word(0x18ca648)=0;
        for (auto& unit:units) orders32::Detach(unit);
    }
    void Active(bool yes) {
        Word(0x18ca63c)=yes?view.Address():0;
        Verify(Call(0xa8ed50,{P(ui.wrapper)})==1);
        Verify(Word(Word(ui.Get()+0x20)-4)==unsigned(yes));
        Call(0x426690,{},{ui.Get(),1});
    }
    void Refresh(U i) {
        clients::Byte(units[0].Address()+0x15d)=i&1;
        units[1].data[0x24c/4]=(i&2)?4:0;
        clients::Byte(units[0].Address()+0x15e)=bool(i&4);
        if (i&8) ++view.data[0x4f0/4];
        Call(0xa89da0,{},{view.Address()});
    }
    void Submit(const char* expr) {
        if (ui.Run(expr)) {
            std::fprintf(stderr,"%s: %s\n",expr,reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        std::printf("%s ",reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
        Call(0x426690,{},{ui.Get(),1});
        Show(view.data[0x4f0/4]);
        for (U j=0;j<3;++j) {
            Show(view.Selected(12+j));
            U v=q[j].Commands();
            Show((Word(v+4)-Word(v))/8);
        }
    }
};
} // namespace userselection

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
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    orders32::RegisterUserForms();
    for (auto init:{0x108d850,0xacc960,0xab1630,0xaaf070}) Call(init);
    HookJump(0xa3d350,reinterpret_cast<void*>(userselection::Original::Observe));
    HookJump(0xa3c9b0,reinterpret_cast<void*>(userselection::Original::End));
    {
        bind32::EntitiesSession catalog(userselection::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        userselection::Run<userselection::Original>(catalog.rules,argc>1?std::atoi(argv[1]):64);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
