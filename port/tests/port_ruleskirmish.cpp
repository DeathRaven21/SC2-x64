#include "rule_items.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/LuaTable.h"
#include "ruleskirmish_fixture.h"

namespace ruleskirmish {
using namespace bindtest;
struct Driver : Items {
    using Items::Items;
    void Seed() { rules->mCategories.Add("LAND",*rules->AtOrdinal(0)); }
    std::string Index(unsigned kind) const {
        switch (kind) {
        case 0: return Entries(rules->mSkirmishEngineers);
        case 1: return Entries(rules->mSkirmishFactories);
        case 2: return Entries(rules->mSkirmishForms);
        case 3: return Entries(rules->mSkirmishResponses);
        case 4: return Entries(rules->mSkirmishBases);
        case 5: return Entries(rules->mSkirmishArchetypes);
        default: std::abort();
        }
    }
    std::string Record(unsigned kind) const {
        auto result=Index(kind)+Catalog();
        Check(rules->NextBlueprintOrdinal()==2);
        auto* entry=rules->AtOrdinal(1);
        if (kind<3) {
            const auto& item=dynamic_cast<RAiSkirmishItemBlueprint&>(*entry);
            for (auto& group:item.mConditions)
                for (auto& c:group)
                    for (auto* set:{&c.mConditionCategoryOne,&c.mConditionCategoryTwo})
                        result+=char(set->mHelper.mRules==rules.get())+bpdata::U32(unsigned(set->mSet.Count()));
        } else if (kind==3) {
            ScriptState dest;
            auto target=LuaNil(dest.Get());
            dynamic_cast<RAiSkirmishResponseBlueprint&>(*entry).CopyResponseData(target);
            Check(target.Push());
            result+=bpdata::Export(dest.Get(),-1);
            lua_pop(dest.Get(),1);
        }
        return result;
    }
};
}
int main(int argc,char** argv) {
    bindtest::Metadata(Moho::RuleSkirmishBindings);
    return ruleskirmish::Run<ruleskirmish::Driver>(argc>1 ? std::atoi(argv[1]) : 120);
}
