#include "user_research.h"
#include "army_constant.h"
#include "script_state.h"
#include "../userarmylua_fixture.h"

namespace userarmylua {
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
    clients::Host local{1,1,false};
    U send[2]{};
    local32::Driver driver{P(send),1};
    script32::State ui;
    researchui32::Army armies[2];
    researchui32::Database db;
    researchui32::View view{db,driver,armies};
    researchui32::Technology tech;
    explicit Original(const Plan& p):db(p.source) {
        Call(0x7f0970,{P(send),P(&manager)});
        U client=Call(0x5ddf70,{0,local.m},{P("player"),0,42,p.sender});
        U sources=Call(Word(Word(client)),{0,client});
        if (!p.sources) Call(0x402df0,{0,sources});
        if (p.sources==2) {
            U out[3]{};
            Call(0x404650,{0,0,0,0,p.sender+1,P(out)},{sources});
        }
        driver.memory[2]=local.m;
        driver.Set(p.beat,0,1);
        view.Focus(p.focus);
        view.pointers[1]=view.pointers[0];
        auto* army=armies[0].data;
        army[0]=p.army;
        army[0x2ac/4]=100;
        tech.costs[0]=101;tech.costs[1]=203;tech.costs[2]=301;
        tech.Bind(armies[0],p.tech,0x45,3);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    }
    void Run(const char* script) {
        if (ui.Run(script,"@army")) {
            std::fprintf(stderr,"%s: %s\n",script,reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
    }
    void Read() {
        auto* node=tech.node;
        Show(armies[0].data[0x2ac/4]);
        Show(node[0x2c/4]);Show(node[0x30/4]);
        Show((node[0x40/4]-node[0x3c/4])/4);
        for (U i=node[0x3c/4];i!=node[0x40/4];i+=4) Show(Word(i));
        U v=armies[0].Commands();
        Show((Word(v+4)-Word(v))/8);
        for (U i=Word(v);i!=Word(v+4);i+=8) {
            U c=Word(i);
            Show(Word(c+4));Show(Word(c+8));Show(Word(c+12));Show(Word(c+16));Show(Word(c+32));
        }
    }
};
} // namespace userarmylua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0xa40e50);
    Call(0xa410d0);
    int result=userarmylua::Run<userarmylua::Original>(argc,argv);
    army32::ReleaseConstants();
    return result;
}
