#include "rule_entities.h"
#include "user_order.h"
#include "../usercap_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    Call(0xb661b0);
    Call(0x108b270);
    {
        script32::State ui;
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        usercap::Test(argc>1?std::atoi(argv[1]):64,[&](const std::string& expr) {
            blueprint32::Run(ui,expr);
            return blueprint32::Result(ui);
        });
        if (ui.Top()) std::abort();
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
}
