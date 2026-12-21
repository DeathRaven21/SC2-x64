#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace attachlua {
using U=std::uint32_t;
inline U Bits(float value) {
    U r;
    std::memcpy(&r,&value,sizeof(r));
    return r;
}
inline constexpr const char* names[]{"base","actor","lamp"};
inline void Emit(U n) { std::printf("%x.",n); }

inline constexpr char init[]=R"lua(
brain,other={},{}
local mt={__index=moho.entity_methods}
local function make(name) return setmetatable({name=name},mt) end
base,actor,lamp=make("base"),make("actor"),make("lamp")
local bones={0,3,1.9,-1,-2,-3.5,"-2","missing","3",false}
local function parents()
    return base:GetParent().name..":"..actor:GetParent().name..":"..lamp:GetParent().name
end
function sample(tick)
    local i=math.floor(tick/4)
    local p=tick%4
    local b=bones[1+(i%11)]
    local own=bones[1+((i+2)%11)]
    if p==0 then
        assert(select('#',actor:AttachBoneTo(own,base,b))==0)
        assert(select('#',lamp:AttachTo(base,b))==0)
        result=parents()
    elseif p==1 then
        assert(select('#',lamp:SetParentOffset({i*.5, i-50, -i}))==0)
        -- A duplicate and a cycle leave both children in place.
        lamp:AttachTo(actor,8)
        base:AttachTo(lamp,-2)
        result=parents()
    elseif p==2 then
        if i%2==0 then
            local key=(i%4==0 and b) or 6
            assert(rawequal(base:DetachAll(key,true),base))
            result=parents()
        else
            local success
            if i%13==1 then success=actor:DetachFrom(true)
            elseif i%13==3 then success=actor:DetachFrom(true,nil)
            else success=actor:DetachFrom(i%3==0,i%5==0) end
            result=tostring(success)..":"..parents()
        end
    else
        local a=actor:DetachFrom()
        local c=lamp:DetachFrom(true,nil)
        result=tostring(a)..":"..tostring(c)..":"..parents()
    end
end
)lua";

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):528;
    for (U i=0;i<n;++i) {
        d.Step(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace attachlua