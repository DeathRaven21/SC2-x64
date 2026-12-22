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
        client.Active(false);
        client.Submit("assert(not SessionIsActive() and not DebugFacilitiesEnabled()) "
                      "assert(select('#',ValidateUnitsList{a,b})==0) rec(nil)");
        client.Active(true);
        for (auto* expr:{
                "assert(SessionIsActive() and not DebugFacilitiesEnabled()) rec(nil)",
                "rec(ValidateUnitsList(nil))",
                "rec(ValidateUnitsList(true))",
                "rec(ValidateUnitsList({c,expired,a,c,b,a}))",
                "local insert=table.insert table.insert=function(t,u) insert(t,1,u) end "
                    "rec(ValidateUnitsList({a,b,c})) table.insert=insert",
                "rec(SelectUnits{b,a,b})",
                "SimCallback({Func='OnControlGroupApply',Args={12,13}})",
                "SimCallback({Func='selected',Args=23},true)",
                "SimCallback({Func='empty'},false)",
                "SimCallback({Func='test',Args='string'},0,'extra')",
                "SimCallback({Func='sendPayloadAndSelectedUnits',Args={30,1,'test',false,-2}},true)",
                "SimCallback({Func='trace',Args=true},nil)",
                "rec(ValidateUnitsList({b,c,expired,b,a},1))",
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
                "rec(SelectUnits(nil))",
                "SimCallback({Func='EmptySelection', Args={}},true)"}) {
            client.Submit(expr);
            std::putchar('\n');
        }
        client.Submit("rec(SelectUnits{a,b,c})");
        client.Refresh(i);
        client.Submit("rec(GetSelectedUnits())");
        client.Refresh(i&4);
        client.Submit("rec(GetSelectedUnits())");
        std::putchar('\n');
    }
}
} // namespace userselection
