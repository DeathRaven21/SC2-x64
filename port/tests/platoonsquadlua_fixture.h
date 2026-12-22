#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace platoonsquadlua {
using U=std::uint32_t;
inline constexpr const char* init=R"lua(
local tasks={
    "Hunt","NavalHunt","LandAttack","LandGuardExpansion","AirAttack",
    "NavalAttack","TransportAttack","EngineerBuild","EngineerPatrol","EngineerRepairUnfinished",
    "EngineerExpansionBase","Wait","Artillery","ShieldMelter","TML",
    "Nuke","AntiNuke","Commander","CommanderHead","AirScout",
    "LandScout","NeuralLandAttack","NeuralAirAttack","NeuralBomberAttack","NeuralNavalAttack",
    "NUCAttack","LandGuardBase","AirGuardBase","NavalGuardBase","RogueNanite",
    "UnitMagnet","EngineerReclaim","EngineerAssist","MassFab","Aegis",
    "Illuminator","FactoryBuild","TeleporterReset",
}
local squads={"Unassigned","Attack","Artillery","Guard","Support","Scout"}
local function vector(v)
    if v==nil then return "-" end
    return v[1]..","..v[2]..","..v[3]
end
local function state(flag)
    if flag then return "1" end
    return "0"
end
function sample(i)
    assert(p0:SetPlatoonTask(tasks[1+math.mod(i,38)])==nil)
    assert(p2:GetPlatoonPosition()==nil)
    result=vector(p0:GetPlatoonPosition())
    for j=1,6 do
        local kind=squads[j]
        local list=p0:GetSquadUnits(kind)
        local ids="-"
        if list then
            ids=""
            for _,unit in ipairs(list) do ids=ids..unit.id end
        end
        result=result.." ["..vector(p0:GetSquadPosition(kind)).."] "..ids.." "..
            state(p0:IsAttacking(kind))..state(p0:IsMoving(kind))..
            state(p0:IsPatrolling(kind))..state(p0:IsFerrying(kind))
    end
end
)lua";
constexpr U count=7;
constexpr U squad[count]={3,1,3,0,1,1,3};
struct Position { float x,y,z; };
struct Scene {
    U i;
    Position Pos(U j) const {
        return {(int(i*3+j*43)%277-139)*.3125f,(int(j*j)-11)*.625f,(int(i*j)%531-113)*.1875f};
    }
    U States(U j) const {
        U bits=(i*73+43*j*j)^(i>>(j%4));
        return ((bits&3)<<2)|((bits&4)<<10)|((bits&8)<<18);
    }
    bool Dead(U j) const { return (i+j*7)%5==0 || i%11==4; }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    const U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Trial(Scene{i});
    return 0;
}
} // namespace platoonsquadlua
