#pragma once
#include "worldidle_fixture.h"
#include "float_fixture.h"

namespace worldselect {
constexpr const char* advanceUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'MOBILE','ENGINEER','TECH1'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY','STRUCTURE','TECH2'}}
RegisterUnitBlueprint{BlueprintId='lab',Categories={'FACTORY','STRUCTURE','TECH3','EXPERIMENTAL','PARALLELBUILDER'}}
RegisterUnitBlueprint{BlueprintId='elite',General={QuickSelectPriority=8},Categories={'ENGINEER'}}
RegisterUnitBlueprint{BlueprintId='lead',General={QuickSelectPriority=1},Categories={'MOBILE','COMMAND'}}
RegisterUnitBlueprint{BlueprintId='sibling',General={QuickSelectPriority=8},Categories={'MOBILE'}}
RegisterUnitBlueprint{BlueprintId='spotter',Categories={'MOBILE','SCOUT','ENGINEER'}}
RegisterUnitBlueprint{BlueprintId='exp',Categories={'EXPERIMENTAL','FACTORY','AIR'}}
)lua";

struct AdvancePlan : IdlePlan {
    U index;
    explicit AdvancePlan(U i) : IdlePlan(i),index(i) {
        observer=false;
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.category=i%4==0 ? j : i%4==1 ? j+3 : (i/3+5*j)%8;
            unit.selected=false;
        }
    }
    bool Owner(U j) const { return index%13!=4 || j!=1; }
    bool Built(U j,U frame) const { return frame==0 && (index+j)%5==0; }
    bool Dead(U j,U frame) const { return frame>=5+(index+j)%3; }
    bool Busy(U j,U frame) const { return frame==3 && (index+j)%3!=0; }
    bool CanRevive(U j,U frame) const { return frame<8 && (index+j)%2; }
    bool Hidden(U j,U frame) const { return (index+j+frame)%11==0; }
    bool Vision(U frame) const { return (index+frame)%9!=0; }
    unsigned Focus(U frame) const { return (index+frame)%4-1; }
    unsigned Radius(U j,U frame) const {
        const U value=(index+j+frame)%7;
        return ((index+j)&1 ? 0x80000000u : 0u)|(value==1 ? 0 : value*3);
    }
    float X(U j,U frame) const { return 32.25f+7*j+2*frame; }
    float Z(U j,U frame) const { return 38.75f+5*j+3*frame; }
};

template<class Driver,class Rules> void AdvanceTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        AdvancePlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Init(p);
        d.Begin(p);
        Show(i);
        for (U frame=0;frame<9;++frame) {
            d.Step(p,frame);
            d.Inspect();
            d.Quick();
            if (frame==0 || frame==1 || frame==4) d.Next((frame+i)%2);
        }
        d.End();
        d.Finish();
        std::puts("");
    }
}
} // namespace worldselect
