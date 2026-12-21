#pragma once
#include "userorders_fixture.h"

namespace userlua {
using userorders::U;
using userorders::Show;
using userorders::Wire;
inline void Verify(bool result) { if (!result) std::abort(); }
constexpr const char* records=R"lua(
RegisterUnitBlueprint{BlueprintId='factory',Categories={'FACTORY','STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='tank',Categories={'MOBILE'}}
)lua";

template<class Driver,class Rules> void Run(Rules rules,U count) {
    for (U i=0;i<count;++i) {
        Driver client(rules,i);
        Show(i);
        for (auto* script:{
                "IssueCommand('Stop',nil)",
                "IssueCommand('Move',nil,false,true)",
                "IssueCommand('Guard','payload',true)",
                "IssueCommand('Stop',{a=11},nil,false)",
                "IssueCommand('None',nil)",
                "IssueBlueprintCommand('BuildFactory','tank',2.75)",
                "IssueBlueprintCommand('BuildFactory','TANK',2,true)",
                "IssueBlueprintCommand('BuildFactory','tank',0)",
                "IssueBlueprintCommand('BuildFactory','missing',2,false)",
                "IssueBlueprintCommand('BuildMobile','tank',1,true)",
                "IssueBlueprintCommand('BuildMobile','tank','2')"}) {
            client.Submit(script);
            std::putchar('\n');
        }
    }
}
} // namespace userlua
