#include "rule_items.h"
#include "../src/moho/WeaponBlueprint.h"
#include "ruleweapon_fixture.h"

namespace ruleweapon {
using namespace bindtest;
struct Driver : Items {
    using Items::Items;
    std::string Record() const {
        Check(rules->NextBlueprintOrdinal()==1);
        auto& weapon=dynamic_cast<RWeaponBlueprint&>(*rules->AtOrdinal(0));
        return bpdata::U32(weapon.mSalvoSize)+Entries(rules->mWeapons)+Global("input")+Catalog();
    }
};
}
int main(int argc,char** argv) {
    bindtest::Metadata(Moho::RuleWeaponBindings);
    return ruleweapon::Run<ruleweapon::Driver>(argc>1 ? std::atoi(argv[1]) : 81);
}
