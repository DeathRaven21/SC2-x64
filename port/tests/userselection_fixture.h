#pragma once
#include "userorders_fixture.h"

namespace userselection {
using userorders::U;
using userorders::Show;
using userorders::Wire;
inline void Verify(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"userselection check at %u\n",line);std::abort(); }
}

constexpr const char* records=R"lua(
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='tank',Categories={'SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='cargo',Categories={'SELECTABLE','POD'}}
RegisterUnitBlueprint{BlueprintId='unselectable',Categories={'STRUCTURE'}}
)lua";
constexpr const char* script=R"lua(
a={id=1} b={id=2} c={id=3} expired={id=4}
function list(t)
    if t==nil then return 'nil' end
    local text=''
    for i=1,table.getn(t) do text=text..t[i].id end
    return '['..text..']'
end
function rec(t)
    result=list(t)..list(GetSelectedUnits())
end
)lua";
struct Plan {
    U index,kind,movement,parent;
    bool dead,carried,disabled,observer;
    explicit Plan(U i) : index(i),kind(1+i%3),movement(i%12),parent(i%5==2?13:12),
        dead(i%7==3),carried(i%4<3),disabled(i%11==6),observer(i%13==9) {}
};
template<class Driver,class Rules> void Run(Rules rules,U count) {
    for (U i=0;i<count;++i) {
        Driver client(rules,Plan(i));
        Show(i);
        for (auto* expr:{
                "rec(nil)",
                "rec(SelectUnits{b,a,b})",
                "rec(SelectUnits{a,b})",
                "IssueUnitCommand({b,a,b},'Guard','payload',false)",
                "IssueUnitCommand({a,b},'Move',false,true)",
                "IssueUnitCommand({a},'Stop',nil,true)",
                "IssueUnitCommand({b},'Guard',false)",
                "rec(SelectUnits{c})",
                "IssueUnitCommand({a},'Move')",
                "rec(SelectUnits{c,c,b})",
                "IssueCommand('Stop',nil)",
                "rec(SelectUnits{expired,a})",
                "rec(SelectUnits{})",
                "rec(SelectUnits(nil))"}) {
            client.Submit(expr);
            std::putchar('\n');
        }
    }
}
} // namespace userselection
