#include "rule_entities.h"
#include "../ruleentities_fixture.h"

namespace ruleentities {
using namespace bind32;
struct Driver : EntitiesSession {
    using EntitiesSession::EntitiesSession;
    std::string Record(unsigned kind) const {
        constexpr U offsets[]{0x5c,0x74,0x68,0x80};
        constexpr U next[]{0x5c4870,0x5cd700,0x5cd6b0,0x5cd750};
        auto result=Entries(offsets[kind],next[kind])+Catalog();
        if (kind==0) result+=Build(Call(0x5b6f60,{0,rules},{0}));
        return result;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bind32::Entities();
    bind32::Install({0,1,2,3});
    bind32::CategoryBindings();
    bind32::CheckUninitialized();
    int result=ruleentities::Run<ruleentities::Driver>(argc>1 ? std::atoi(argv[1]) : 64);
    entitytest::Shutdown();
    return result;
}
