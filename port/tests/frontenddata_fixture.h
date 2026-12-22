#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace frontenddata {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char setup[]=R"(
function show(x)
    local t=type(x)
    if t=='string' then return #x..':'..x:gsub('%z','~') end
    if t=='function' then return t end
    if t~='table' then return tostring(x) end
    local s='{'
    for k,v in pairs(x) do s=s..show(k)..'='..show(v)..',' end
    return s..'}'
end
result=''
reads,writes=0,0
FrontEndData=setmetatable({},{
    __index=function() reads=reads+1 return 'bad read' end,
    __newindex=function() writes=writes+1 end
})
)";
constexpr const char exercise[]=R"(
local keys={'config',false,1,-5,'a\000b',3.125,true,0}
local key=keys[1+(i%8)]
local shared={'v\000x',i,ok=true}
local values={false,'a\000b',1.5,-i,shared,{x=shared,y=shared,nested={{i},false}},true}
local value=values[1+(math.floor(i/2)%8)]
local old=GetFrontEndData(key)
local n=select('#',SetFrontEndData(key,value))
local a=GetFrontEndData(key)
local b=GetFrontEndData(key)
result=n..':'..show(old)..':'..show(a)..':'..tostring(a==b)..':'..tostring(a==value)
if type(a)=='table' then a[1]='changed' end
shared[2]=false
result=result..':'..show(GetFrontEndData(key))..':'..show(b)
if i%5==0 then
    SetFrontEndData(key,nil)
    result=result..':'..show(GetFrontEndData(key))
end
)";
constexpr const char inspect[]=R"(
result=reads..':'..writes..':'..show(FrontEndData)
)";
constexpr const char trace[]=R"(
FrontEndData=false
debug={traceback=function(msg,level) return 'level'..level..':'..msg end}
)";
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        bool cross=((i/3)&1)!=0;
        if (i%13==0) {
            d.Execute(false,setup);
            d.Execute(true,setup);
        }
        auto trial=d.Execute(cross,"i="+std::to_string(i)+" "+exercise);
        auto first=d.Execute(false,inspect);
        auto other=d.Execute(true,inspect);
        std::printf("%u %s %s %s\n",i,trial.c_str(),first.c_str(),other.c_str());
    }
    d.Errors();
    return 0;
}
} // namespace frontenddata