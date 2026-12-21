#pragma once
#include "float_fixture.h"
#include <string>

namespace aiattack {
using U=std::uint32_t;
constexpr U count=20;
constexpr U widths[]{156,128,31,64,95,1120,72,32};
constexpr U heights[]{139,128,63,128,64,96,93,32};
constexpr U indices[]{2,5,8};
inline U ArmyOf(U j) { return j<6 ? 0u : j<16 ? 1u : 2u; }
inline U Enemy(U i) { return i%7==0 ? 0u : i%7==4 ? 2u:1u; }
inline U Id(U j) { return (indices[ArmyOf(j)]<<20)+j; }
inline U Flags(U i,U j) {
    if (i%13==0) return j<6 ? 1:0;
    if (i%13==1) return 0;
    return ((i^j)*100919u+i*7057u+j*8173u)>>9;
}
struct Point { float x,y,z; };
inline Point Position(U i,U j) {
    if (i%13==1) {
        if (j<6) return {16,0,16};
        if (j>=16) return {48,0,16};
        return {16,0,48};
    }
    if (j==8) return {32,0,64};
    if (j==12 && i%8==5) return {1024,59,32};
    U n=Flags(i,j);
    return {float(n%111u)+.25f,float(n%47u)*.125f,float((n>>7)%119u)+.75f};
}
inline constexpr const char* init=R"lua(
brain={id=1} other={id=2} third={id=3}
setmetatable(brain,{__index=moho.aibrain_methods})
function sample(i)
    local function closest(which)
        local a=brain:FindClosestArmyWithBase(which)
        return a and a.id or -1
    end
    local out={closest('enemy'),closest('ally'),closest('neutral'),closest('3')}
    local r
    if i%5==0 then r=brain:SetUpAttackVectorsToArmy()
    elseif i%5==1 then r=brain:SetUpAttackVectorsToArmy(nil)
    elseif i%5==2 then r=brain:SetUpAttackVectorsToArmy(even)
    elseif i%5==3 then r=brain:SetUpAttackVectorsToArmy(all,'tail')
    else r=brain:SetUpAttackVectorsToArmy(empty) end
    out[5]=r==brain and 'self' or r==even and 'even' or r==empty and 'empty' or tostring(r)
    local calls=0
    local insert=table.insert
    table.insert=function(t,x) calls=calls+1;insert(t,x) end
    local points=brain:GetAttackVectors()
    table.insert=insert
    if points then
        assert(calls==#points)
        for j,p in ipairs(points) do
            out[j+5]=table.concat({p.px,p.py,p.pz,p.vx,p.vy,p.vz},',')
        end
    else out[6]='nil' end
    result=table.concat(out,' ')
end
)lua";

template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    Driver::Containers();
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (U i=0;i<n;++i) d.Step(i);
    return 0;
}
} // namespace aiattack
