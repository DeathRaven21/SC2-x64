#pragma once
#include "freshproduction_fixture.h"

namespace scriptcostume {
using namespace freshproduction;
struct Trial : Plan {
    std::string create;
    inline static constexpr const char* actions[]={
        "actor:AddCostumeSet('MISS','bad') actor:RemoveCostumeSet('miss','bad')",
        "assert(select('#',actor:AddCostumeSet('CoAt',layer))==0)",
        "actor:AddCostumeSet('coat',layer) actor:AddCostumeSet('hat','Default')",
        "assert(select('#',actor:ApplyCostume())==0)",
        "assert(select('#',actor:RemoveCostumeSet('coat',layer))==0) actor:ApplyCostume()",
        "actor:RemoveCostumeSet('coat',layer) actor:ApplyCostume()",
        "actor:RemoveCostumeSet('hat','Default') actor:ApplyCostume()"
    };
    explicit Trial(U i):Plan(i,false,nullptr) {
        records.insert(0,R"lua(
RegisterEntityCostumeBlueprint {BlueprintId='a',Source='/costumes/a.bp',
    CostumeCategories={'Head','Body'}}
RegisterEntityCostumeBlueprint {BlueprintId='b',Source='/costumes/b.bp',
    CostumeCategories={'Head'}}
RegisterEntityCostumeSetBlueprint {BlueprintId='coat',Source='/costumes/coat.bp',
    Costumes={{CostumeName='a'},{CostumeName='missing'}}}
RegisterEntityCostumeSetBlueprint {BlueprintId='hat',Source='/costumes/hat.bp',
    Costumes={{CostumeName='b'}}}
)lua");
        if (i%5) {
            std::string fields=i&2 ? "DefaultSets={'hat'},RequiredCostumeCategories={'Head'}":"";
            records.insert(records.rfind("Defense="),"Costume={Enabled=true,"+fields+"},");
        }
        create=std::string("actor=CreateInitialArmyUnit(1,'tank') assert(actor) layer=")+
               (i&1 ? "'Dynamic'":"'Default'");
    }
};
} // namespace scriptcostume
