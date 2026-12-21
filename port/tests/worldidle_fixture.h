#pragma once
#include "worldinput_fixture.h"

namespace worldselect {
constexpr const char* idleUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'MOBILE','ENGINEER','TECH1'}}
RegisterUnitBlueprint{BlueprintId='upgraded',Categories={'MOBILE','ENGINEER','TECH2'}}
RegisterUnitBlueprint{BlueprintId='heavy',Categories={'MOBILE','ENGINEER','TECH3'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY','STRUCTURE','TECH1'}}
RegisterUnitBlueprint{BlueprintId='yard',Categories={'FACTORY','STRUCTURE','TECH2'}}
RegisterUnitBlueprint{BlueprintId='testlab',Categories={'FACTORY','STRUCTURE','EXPERIMENTAL','TECH3'}}
RegisterUnitBlueprint{BlueprintId='tower',Categories={'FACTORY','STRUCTURE','TECH1','TECH2'}}
RegisterUnitBlueprint{BlueprintId='plain',Categories={'MOBILE'}}
)lua";
constexpr const char* idleScript=R"lua(
a,b,c={tag='a'},{tag='b'},{tag='c'}
local function record(values)
    if values then
        for j=1,#values do result=result..values[j].tag end
        result=result..'/'
    else result=result..'-' end
end
function inspectIdle()
    record(GetIdleEngineers())
    record(GetIdleFactories())
    record(GetValidAttackingUnits())
end
)lua";
struct IdlePlan : Plan {
    U engineers,factories,experimental,target;
    bool observer;
    explicit IdlePlan(U i):Plan(i) {
        U seed=(i*0x9e3779b9u);seed^=seed>>16;
        engineers=seed&7;factories=(seed>>3)&7;experimental=(seed>>6)&7;
        if (i%5==1) factories=7;
        if (i%5==2) engineers=7;
        observer=i%29==7;target=(seed>>16)&3;
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.category=(seed>>(9+3*j))%7;
            unit.selected=seed&(1u<<(j+20));
            unit.move=(seed>>(j+23))&1;
            unit.count=0;unit.queued=true;unit.factory=false;unit.dead=false;
        }
    }
};
template<class Driver,class Rules> void IdleTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        IdlePlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        Show(i);
        d.Init(p);
        for (U j=0;j<3;++j) {
            d.Set(j,0,1);d.Set(j,0,p.engineers&(1u<<j));
            d.Set(j,1,1);d.Set(j,1,p.factories&(1u<<j));
            d.Set(j,2,p.experimental&(1u<<j));
        }
        d.Inspect();
        // The original engineer shortcut requires a current army.
        for (int k=0;k<4;++k) d.Next(p.observer || i%2);
        d.Set(i%3,0,0);d.Set((i+1)%3,1,0);
        d.Inspect();
        for (int k=0;k<4;++k) d.Next(p.observer || !(i%2));
        d.Finish();
        std::puts("");
    }
}
} // namespace worldselect
