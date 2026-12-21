#include "rule_items.h"
#include "weapon.h"
#include "game_rules.h"
#include "../ruleweapon_fixture.h"

namespace ruleweapon {
using namespace bind32;
struct Driver : Items {
    using Items::Items;
    std::string Record() const {
        Check(Call(0x5acc30,{0,rules})==1);
        U w=Call(0x5b6f60,{0,rules},{0});
        return bpdata::U32(Word(w+0x3bc))+Entries(0x11c,0x5cd570)+Global("input")+Catalog();
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (unsigned f:{0x51c3f0,0x10655e0,0x1065600,0x1067cf0,0x1067d10,0x1067e10,0x1067e30,0x1068a30}) Call(f);
    weapon32::RegisterWeapon();
    Call(0x106a050);
    Call(0xb661b0);
    bind32::Install({21,22});
    bind32::CheckKeyCleanup({0x5b2200});
    return ruleweapon::Run<ruleweapon::Driver>(argc>1 ? std::atoi(argv[1]) : 81);
}
