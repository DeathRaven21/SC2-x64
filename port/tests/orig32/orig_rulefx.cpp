#include "rule_bindings.h"
#include "effectbp.h"
#include "../rulefx_fixture.h"

namespace rulefx {
using namespace bind32;
struct Driver : Session {
    using Session::Session;
    std::string Record(unsigned kind) const {
        Check(!Call(0x5acc30,{0,rules}));
        auto result=Global("input")+Global("__blueprints");
        U table=rules+(kind==0 ? 0xe4 : kind==1 ? 0x8c : 0xb8);
        U head=Word(table+8),size=Word(table+12);
        Check(size && size<=2);
        result+=bpdata::U32(size);
        for (U node=Word(head);node!=head;node=Word(node)) {
            auto obj=Word(node+12);
            Check(Word(obj+4)==rules);
            result+=bpdata::U32(Word(node+8))+Snapshot(obj);
        }
        return result;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fx32::Register();
    bind32::Install({7,8,9});
    int result=rulefx::Run<rulefx::Driver>(argc>1 ? std::atoi(argv[1]) : 96);
    fx32::Shutdown();
    return result;
}
