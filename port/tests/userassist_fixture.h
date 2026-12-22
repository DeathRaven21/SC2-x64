#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct Pods {
    U i;
    U Stage() const { return i<12 ? 1 : ((i*107205u)>>8)&7; }
    U Drones() const { return i<12 ? 6 : ((i*372019u)>>7)&7; }
    U Focus() const { return i<12 ? 0 : i%8<2 ? ~0u : i/5%2; }
    U Builder(U j) const { return i<12 ? 0 : (i/9+j*i)%4; }
    U Owner(U j) const { return i<12 ? 0 : i%11==j ? 255 : (i>>(j+5))&1; }
    bool Dead(U j) const { return i>=12 && ((i>>(j+1))&1); }
    bool Building(U j) const { return i>=12 && ((i>>(j+3))&1); }
    bool Active() const { return i%17!=12; }
    U Slot(U j) const { return ((i%3)+j*(1+(i/3)%2))%3; }
    float Location(U j) const { return 16.f+float(40*Slot(j)); }
};

constexpr const char* assistScript=R"lua(
local data={}
local insert=table.insert
local trace=''
table.insert=function(t,...)
    trace=trace..select('#',...)
    insert(t,...)
end
local function record(...)
    data[#data+1]=select('#',...)..listtext(...)
end
for _,list in ipairs({false,{}, {a},{b},{c},{c,b,a,c},{a,b,c,a}}) do
    record(GetAssistingUnitsList(list))
end
table.insert=insert
result=table.concat(data,',')..'/'..trace
)lua";
} // namespace userlist
