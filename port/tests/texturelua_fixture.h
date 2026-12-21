#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace texturelua {
using U=std::uint32_t;
inline constexpr const char* names[]{"Base","DISABLED","Damaged","3"};
inline void Trace(const void* addr,U size) {
    auto* p=static_cast<const unsigned char*>(addr);
    for (U i=0;i<size;++i) std::printf("%02x",unsigned(p[i]));
    std::putchar('.');
}

inline constexpr char init[]=R"lua(
brain,other={},{}
actor=setmetatable({},{__index=moho.entity_methods})
local methods={
    "AddManualScrollerU",
    "AddManualScrollerV",
    "AddManualUVRotator",
    "AddThreadScrollerU",
    "AddThreadScrollerV",
    "AddThreadUVRotator",
    "AddPingPongScrollerU",
    "AddPingPongScrollerV",
    "AddPingPongUVRotator",
    "AddManualUVRScroller",
    "AddThreadUVRScroller",
    "AddPingPongUVRScroller",
    "RemoveUVRScroller",
    "AddManualScroller",
    "AddThreadScroller",
    "AddPingPongScroller",
    "RemoveScroller",
    "SetTextureSetIndex",
    "SetTextureSetByName"
}
local sets={"disabled","base","Base","no-such-name","DAMAGED",3,"3"}
local function summarize(...)
    local x=select(1,...)
    return select('#',...)..':'..(x==actor and 'self' or tostring(x))
end
function sample(t)
    local i=t%20
    local j=math.floor(t/20)
    local k=(i+j)%5
    local a=1+(j%3)
    local speed=(j%13-6)*0.125
    if i==0 then
        result=summarize(actor:RemoveUVRScroller(t==0 and -1 or k))
    elseif i<=9 then
        result=summarize(actor[methods[i]](actor,k+.75,speed))
    elseif i<=12 then
        if j%3==1 then
            result=summarize(actor[methods[i]](actor,tostring(k),a+.5))
        else
            result=summarize(actor[methods[i]](actor,k,a,speed,1.75,speed+7.5,2.25))
        end
    elseif i<=17 then
        result=summarize(actor[methods[i]](actor,k,99.5))
    elseif i==18 then
        if j%5==0 then result=summarize(actor:SetTextureSetIndex())
        else result=summarize(actor:SetTextureSetIndex(speed*100)) end
    else
        result=summarize(actor:SetTextureSetByName(sets[1+(j%7)]))
    end
end
)lua";

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):840;
    for (U i=0;i<n;++i) {
        d.Step(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace texturelua
