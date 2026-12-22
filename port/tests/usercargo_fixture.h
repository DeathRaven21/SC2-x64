#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct Loads {
    U i;
    bool Active() const { return i%11!=7; }
    U Focus() const { return i%13==5 ? ~0u : i%17==8 ? 1u : 0u; }
    bool Dead(U j) const { return (i>>j)&1; }
    bool Building(U j) const { return (i>>(j+4))&1; }
    U Size(U j) const { return (i+5*j)%9; }
    U Id(U j,U k) const {
        constexpr U ids[]{13,11,14,13,20,12,0xf0000000u,0,12,14,20};
        return ids[(i/3+5*j+k)%11];
    }
    U Avatars() const { return (i/7)%9; }
    U Entry(U k) const { return i%19==7 ? 3 : (i+k*3)%4; }
};

constexpr const char* cargoScript=R"lua(
local data={}
local function record(...)
    data[#data+1]=select('#',...)..listtext(...)
end
local insert=table.insert
local trace=''
table.insert=function(t,...)
    trace=trace..select('#',...)
    if select('#',...)==2 then trace=trace..(...) end
    insert(t,...)
end
for _,list in ipairs({false,{}, {a},{b},{c},{b,c,a,c}}) do
    record(GetAttachedUnitsList(list))
end
record(GetArmyAvatars())
record(ValidateUnitsList({a,b,c,b}))
table.insert=insert
if #trace>0 then SimCallback({Func='CargoTest',Args={id=3}}) end
result=table.concat(data,',')..'/'..trace
)lua";
} // namespace userlist
