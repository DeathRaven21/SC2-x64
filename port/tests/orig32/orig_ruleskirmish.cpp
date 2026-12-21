#include "rule_items.h"
#include "skirmish_bp.h"
#include "../ruleskirmish_fixture.h"

namespace ruleskirmish {
using namespace bind32;
struct Driver : Items {
    using Items::Items;
    void Seed() {
        reftest::Text name;
        name.assign("LAND",4);
        Call(0x606020,{0,Word(rules+0x1ec)},{P(&name),Call(0x5b6f60,{0,rules},{0})});
    }
    std::string Record(unsigned kind) const {
        constexpr U offsets[]{0x188,0x194,0x1a0,0x1b8,0x1c4,0x1d0};
        constexpr U next[]{0x5cd250,0x5cd2a0,0x5cd2f0,0x5cd390,0x5cd3e0,0x5cd430};
        auto result=Entries(offsets[kind],next[kind])+Catalog();
        Check(Call(0x5acc30,{0,rules})==2);
        U obj=Call(0x5b6f60,{0,rules},{1});
        if (kind<3) {
            for (U group=Word(obj+0xa8);group!=Word(obj+0xac);group+=16)
                for (U p=Word(group+4);p!=Word(group+8);p+=sizeof(skirmish32::Condition)) {
                    auto& c=*reinterpret_cast<skirmish32::Condition*>(p);
                    for (auto* set:{&c.set1,&c.set2})
                        result+=char(set->helper==rules)+bpdata::U32(Call(0x4012e0,{},{P(&set->first)}));
                }
        } else if (kind==3) {
            script32::State dest;
            U target[5]{};
            Call(0x46f3c0,{0,P(target)},{P(dest.wrapper)});
            Call(0x57dc70,{0,0,0,0,P(target),obj});
            Check(target[0]);
            Call(0x4267e0,{0,P(target)});
            result+=bpdata::Export(dest.Get(),-1);
            Call(0x426690,{},{dest.Get(),1});
            Release(target);
        }
        return result;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    abilityvec::RegisterVectors();
    skirmish32::RegisterBlueprints();
    bind32::Install({11,12,13,15,16,17});
    bind32::CheckKeyCleanup({0x5af460,0x5af900,0x5afda0,0x5b06d0,0x5b0b60,0x5b0ff0});
    return ruleskirmish::Run<ruleskirmish::Driver>(argc>1 ? std::atoi(argv[1]) : 120);
}
