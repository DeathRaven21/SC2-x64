#include "rule_items.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/AnimTreeBlueprint.h"
#include "../src/moho/CostumeBlueprint.h"
#include "../src/moho/PlatoonBlueprint.h"
#include "../src/moho/VendorBlueprint.h"
#include "ruleitems_fixture.h"

namespace ruleitems {
using namespace bindtest;
struct Driver : Items {
    using Items::Items;
    std::string Index(unsigned kind) const {
        switch (kind) {
        case 0: return Entries(rules->mVendors);
        case 1: return Entries(rules->mVendorCostumeItems);
        case 2: return Entries(rules->mVendorWeaponItems);
        case 3: return Entries(rules->mAbilities);
        case 4: return Entries(rules->mPlatoons);
        case 5: return Entries(rules->mAnimTrees);
        case 6: return Entries(rules->mRawAnims);
        case 7: return Entries(rules->mAnimPacks);
        case 8: return Entries(rules->mCostumes);
        case 9: return Entries(rules->mCostumeSets);
        default: std::abort();
        }
    }
    std::string Record(unsigned kind) const {
        auto result=Index(kind)+Catalog();
        if (kind==3) {
            for (auto& [key,item]:rules->mAbilities) {
                Check(item->mRules==rules.get());
                result+=bpdata::Text(item->mResourceId.mName);
            }
        }
        if (kind==7) {
            auto pack=rules->mAnimPacks.begin()->second;
            Check(pack->mRawAnimEntries.size()==2 && pack->mTotalLikelihood==5);
            Check(pack->mRawAnimEntries[0].mRawAnim==rules->AtOrdinal(0) && !pack->mRawAnimEntries[1].mRawAnim);
        }
        return result;
    }
};
}
int main(int argc,char** argv) {
    bindtest::Metadata(Moho::RuleItemBindings);
    return ruleitems::Run<ruleitems::Driver>(argc>1 ? std::atoi(argv[1]) : 120);
}
