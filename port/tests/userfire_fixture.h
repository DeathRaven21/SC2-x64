#pragma once
#include "userlist_fixture.h"
#include <string>

namespace userlist {
struct Fire {
    U i;
    bool Dead(U j) const { return (i>>j)&1; }
    U Number(U j) const { return ((i+17u)*(0x1a9ef647u+0x715cf579u*j)); }
    U Caps(U j) const { return Number(j)>>8; }
    U Toggle(U j) const { return Number(j)^0xb73f0c21u; }
    U Script(U j) const { return (Number(j)<<3)^(0x45a8b193u*i); }
    int State(U j) const { return int((i+j*(i%3))%4)-1; }
    std::string Probe() const {
        constexpr const char* bit[]{"0","1","2.75","'3'","7","10","31","32","63","64","-1","256"};
        constexpr const char* current[]{"0","1","2","-1","3","'2'","0.5"};
        constexpr const char* value[]{"false","true","nil","0"};
        return std::string("bit=")+bit[i%12]+" current="+current[i%7]+" value="+value[i%4];
    }
};
constexpr const char* fireScript=R"lua(
local out={}
local function add(v) out[#out+1]=tostring(v) end
local list={b,c,a,c}
for _,t in ipairs({false,{}, {a},{b},{c},list,{a,b}}) do
    add(GetFireState(t))
    add(GetScriptBit(t,bit))
end
add(select('#',ToggleFireState(list,current)))
add(select('#',SetFireState({c,a},'HoldFire')))
add(select('#',SetFireState({b,c},2)))
add(select('#',ToggleScriptBit(list,bit,value)))
add(select('#',ToggleScriptBit(list,bit,not value)))
add(select('#',SetPaused(list,value)))
add(GetFireState(list))
add(GetScriptBit(list,bit))
result=table.concat(out,',')
)lua";
} // namespace userlist
