#pragma once
#include "templategen_fixture.h"

namespace templategen {
constexpr const char scripts[]=R"(
result=''
function show(...)
    local n=select('#',...)
    if n==0 then return 'none' end
    local t=...
    local s=#t..':'..tostring(t[1])..':'..tostring(t[2])
    for k=3,#t do
        local r=t[k]
        s=s..':'..#r..':'..type(r[1])..'='..table.concat(r,'/')
        r[2]=false
    end
    t[1]='mutated'
    return s
end
local function trap() error('table metamethod') end
local meta={__index=trap,__newindex=trap}
function make(i)
    local mode=i%11
    if mode==0 then return false end
    if mode==1 then return {4,5} end
    if mode==2 then return {0,0,1,'bad',false,{},{{},1,2}} end
    local result=setmetatable({i%2==1 and '23.75' or i/8,i%5~=1 and -i/16 or false},meta)
    local ids={i,-1.75,'33.125',0,16777218,false,2147483648,-456789}
    local n=({1,4,16,17,29,50})[1+math.floor(i/4)%6]
    for k=1,n do
        local name=({'uab',i,'uab-'..i..string.rep('X',24),'','ab\000cd'})[(k+i)%5+1]
        local r={name,ids[1+(k+i)%#ids],k%3==1 and '13' or -k*.25,i%7==1 and true or k*3.5}
        if k%4==0 then r[5]=k end
        if mode==4 and k%3==1 then r={3,2,1} end
        if mode==6 and k%5==1 then r=false end
        rawset(result,k+2,r and setmetatable(r,meta) or false)
    end
    return result
end
function replace(i)
    local t=make(i)
    local n=select('#',SetActiveBuildTemplate(t))
    if type(t)=='table' then rawset(t,1,'mutated') end
    return n..':'..show(GetActiveBuildTemplate())..':'..show(GetActiveBuildTemplate())
end
)";
template<class Driver> int LuaTests(int n) {
    Driver d;
    d.Eval(scripts);
    for (U i=0;i<U(n);++i) {
        std::printf("%u ",i);
        const U count=i%24;
        d.Begin(i%17!=1);
        for (U k=0;k<count;++k) d.Add(k,Item(i,k));
        d.Eval("result=select('#',GenerateBuildTemplateFromSelection())..':'..show(GetActiveBuildTemplate())");
        d.Show();
        d.Eval("result=replace("+std::to_string(i)+")");
        d.Show();
        d.Eval("result=select('#',ClearBuildTemplates())..':'..show(GetActiveBuildTemplate())");
        d.Show();
        d.Duplicates();
        d.Release(count);
    }
    return 0;
}
} // namespace templategen
