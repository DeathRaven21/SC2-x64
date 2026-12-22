#pragma once
#include "worldadvance_fixture.h"
#include <string>
#include <limits>

namespace worldselect {
struct QueryCase {
    unsigned i;
    unsigned BP(unsigned j) const { return (i+j)%8; }
    unsigned Id(unsigned j) const { return 11+(j ? i/5 : i)%5; }
    unsigned Size(unsigned j) const { return (i*(j ? 23u : 51u))&255; }
    int State(unsigned j) const { return (i&(16u<<j)) ? (i&(128u<<j)) ? -3 : 7 : 0; }
    float Amount(unsigned j) const {
        if (j<9 && (i+j)%53==0) return std::numeric_limits<float>::infinity();
        if (j<9 && (i+j)%107==0) return std::numeric_limits<float>::quiet_NaN();
        if (j<9 && (i+j)%37==0) return 3e30f;
        return float(int((i*53+j*237)%3000)-727)*0.07625f;
    }
    std::string Name() const {
        switch(i%5) {
        case 0: return {};
        case 1: return "x";
        case 2: return std::string(15,'E');
        case 3: return std::string(16,'W');
        default: return "Custom pilot #"+std::to_string(i);
        }
    }
};
constexpr const char* queryScript=R"lua(
local values={}
local function add(x) table.insert(values,tostring(x)) end
local function unit(x) return x==a and 1 or x==b and 2 or x==c and 3 or x==nil and 4 or 5 end
add(a:GetFootPrintSize())
add(a:IsStunned())
add(a:IsInvulnerable())
add(a:GetCustomName())
add(unit(a:GetFocus()))
add(unit(a:GetGuardedEntity()))
shieldNow=a:GetShieldCurrentValue()
shieldMax=a:GetShieldMaxValue()
local econ=a:GetEconData()
for _,field in ipairs({"energyConsumed","massConsumed","energyRequested","massRequested","energyProduced","massProduced"}) do
  add(econ[field])
end
local count=0
for k,v in pairs(econ) do count=count+1 end
add(count)
add(GetBlueprint(a).BlueprintId)
add(GetBlueprint(a)==GetBlueprint(a))
result=table.concat(values," ")
)lua";
} // namespace worldselect
