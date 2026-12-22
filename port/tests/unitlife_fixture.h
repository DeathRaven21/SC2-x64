#pragma once
#include "worldadvance_fixture.h"

namespace worldselect {
struct Life {
    U i;
    U Category(U j) const { return (i+3*j)%8; }
    U Next() const {
        constexpr U ids[]{13,14,12,15,0xf0000000,13,14,37,15,13,14};
        return ids[(i/2)%7];
    }
    bool Selected(U j) const { return ((i+3*j)&(1u<<j))!=0; }
    bool Flag(U j,unsigned bit) const { return ((i*19+7*j)>>bit)&1; }
    const char* Name(U j) const { return j==0 ? "a" : j==1 ? "b" : "c"; }
    float Value(U j,U k) const { return float(int((i+j*311+k*21)%801)-277)*.5f; }
};
constexpr const char* initLife=R"lua(
local oldImport=import
function import(path)
    if path~='/lua/ui/game/selection.lua' then return oldImport(path) end
    return {AddUnitToSelectionSet=function(name,u)
        assert(u:HasSelectionSet(name))
        result=result..'+'..name..(u==b and 'B' or 'C')
        if mutate then a:RemoveSelectionSet('z') end
    end}
end
a:AddSelectionSet('first')
a:AddSelectionSet('very long selection set name')
a:AddSelectionSet('z')
b:AddSelectionSet('first')
c:AddSelectionSet('c')
)lua";
constexpr const char* finalLife=R"lua(
result=result..'['..table.concat(b:GetSelectionSets(),',')..';'..table.concat(c:GetSelectionSets(),',')..']'
)lua";
template<class Host,class Rules> void Lifetimes(Rules rules,U count) {
    Data data;
    for (U i=0;i<count;++i) {
        Host h(data,rules);
        h.Run({i});
        std::putchar('\n');
    }
}
} // namespace worldselect
