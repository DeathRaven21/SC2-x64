#pragma once
#include "worldselect_fixture.h"

namespace worldselect {
constexpr const char* targetRecords=R"lua(
RegisterUnitBlueprint{BlueprintId='truck',Categories={'TRANSPORTATION','TRANSPORTFOCUS'}}
RegisterUnitBlueprint{BlueprintId='teleporter',Categories={'TELEPORTATION','TRANSPORTFOCUS'}}
RegisterUnitBlueprint{BlueprintId='beacon',Categories={'FERRYBEACON','TRANSPORTFOCUS'}}
RegisterUnitBlueprint{BlueprintId='hangar',Categories={'FACTORY','AIRSTAGINGPLATFORM','TRANSPORTFOCUS'}}
RegisterUnitBlueprint{BlueprintId='platform',Categories={'PODSTAGINGPLATFORM'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION','TRANSPORTFOCUS','CANTRANSPORTCOMMANDER'}}
RegisterUnitBlueprint{BlueprintId='land',Categories={'OVERLAYDIRECTFIRE'}}
RegisterUnitBlueprint{BlueprintId='acu',Categories={'COMMAND','OVERLAYDIRECTFIRE'}}
RegisterUnitBlueprint{BlueprintId='experimental',Categories={'EXPERIMENTAL','OVERLAYDIRECTFIRE'}}
RegisterUnitBlueprint{BlueprintId='bomber',Categories={'AIR','OVERLAYANTIAIR'}}
RegisterUnitBlueprint{BlueprintId='drone',Categories={'POD','AIR','CANNOTUSEAIRSTAGING'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY'}}
RegisterUnitBlueprint{BlueprintId='reclaim',Categories={'RECLAIMABLE','RECLAIMFRIENDLY'}}
RegisterUnitBlueprint{BlueprintId='vendor',Categories={'VENDOR'}}
RegisterUnitBlueprint{BlueprintId='silo',Categories={'SILO'}}
RegisterUnitBlueprint{BlueprintId='gate',Categories={'CAMPAIGNGATE'}}
RegisterUnitBlueprint{BlueprintId='ally',Categories={'TRANSPORTATION','TRANSPORTALLIES'}}
RegisterUnitBlueprint{BlueprintId='enemy',Categories={'TRANSPORTATION','TRANSPORTENEMIES'}}
)lua";
struct TargetPlan : Plan {
    U layers[3]{},flags[3]{},target,slots;
    bool building[3]{},fly[3]{},force[3]{};
    explicit TargetPlan(U i) : Plan(i),target(i%43==0?3:i%13==0?0:2),slots((i/18)%6) {
        for (U j=0;j<3;++j) {
            U state=0x9e3779b9u*(i+13*j+17);state^=state>>16;
            auto& src=units[j];
            src.category=j==0?(i/18)%12:j==1?(state>>10)%12:i%18;
            src.path=i%5==1?1:7;
            src.selected=i%41!=0 && (j==0 || (j==1 && i%5==2));
            src.dead=(state>>7)%19==0;
            layers[j]=(state%11==0)?2:src.category==9?16:1;
            flags[j]=(state>>11)&7;
            building[j]=(state>>15)%17==0;
            fly[j]=src.category==9 || src.category==10;
            force[j]=(state&16)!=0;
        }
    }
};
template<class Driver,class Rules> void Targets(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        TargetPlan p(i);
        grids.Apply(i);
        Driver driver(grids,rules);
        Show(i);
        driver.Apply(p);
        driver.Query(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
