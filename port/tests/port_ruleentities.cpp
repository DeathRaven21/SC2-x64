#include "rule_entities.h"
#include "ruleentities_fixture.h"

namespace ruleentities {
using namespace bindtest;
struct Driver : EntitiesSession {
    using EntitiesSession::EntitiesSession;
    std::string Index(unsigned kind) const {
        switch (kind) {
        case 0: return Entries(rules->mUnits);
        case 1: return Entries(rules->mProps);
        case 2: return Entries(rules->mProjectiles);
        case 3: return Entries(rules->mMeshes);
        default: std::abort();
        }
    }
    std::string Record(unsigned kind) const {
        auto result=Index(kind)+Catalog();
        if (kind==0) result+=Build(dynamic_cast<RUnitBlueprint&>(*rules->AtOrdinal(0)));
        return result;
    }
};
}
int main(int argc,char** argv) {
    bindtest::Metadata(Moho::RuleEntityBindings);
    bindtest::Entities host;
    {
        bindtest::EntitiesSession session("RegisterUnitBlueprint{BlueprintId='seed'}");
        auto& fields=dynamic_cast<Moho::RUnitBlueprint&>(*session.rules->AtOrdinal(0)).mGeneral;
        bptest::Check(!fields.mBuildIconPage && !fields.mBuildIconIndex && !fields.mBuildIconSortPriority);
    }
    return ruleentities::Run<ruleentities::Driver>(argc>1 ? std::atoi(argv[1]) : 64);
}
