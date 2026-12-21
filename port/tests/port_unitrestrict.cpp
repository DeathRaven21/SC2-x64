#include "unit_methods.h"
#include "unitrestrict_fixture.h"
#include "../src/moho/UnitCapabilityLua.h"

namespace unitrestrict {
using namespace unitmethods64;
struct CatalogProbe : Catalog {
    mutable RUnitBlueprint bp{"sample",this};
    RBlueprint* AtOrdinal(int i) const override {
        bp.mBlueprintOrdinal=i;
        return &bp;
    }
};
struct Native : Scene<UnitCapabilityBindings> {
    CatalogProbe probe;
    Native() : Scene("RestoreBuildRestrictions",init) {}
    void Put(const char* name,std::initializer_list<U> items) {
        PutCategory(game.L,probe,name,items);
    }
    void Step(const std::string& code) {
        actor.mVariable.mUnknown116=false;
        aibrain64::Run(game.vm,code);
        const auto& cat=actor.GetAttributes().mCategory;
        const auto& words=cat.mSet.mWords;
        Record(actor.mVariable.mUnknown116,cat.mHelper.mRules==&probe,
               cat.mSet.mFirstWord,words.begin(),words.end());
    }
};
} // namespace unitrestrict
int main(int argc,char** argv) { return unitrestrict::Cases<unitrestrict::Native>(argc,argv); }
