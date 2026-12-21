#pragma once
#include "float_fixture.h"
#include "buildoccupancy_fixture.h"
#include <string>

namespace aipick {
using U=std::uint32_t;
using V=gpg::Vector3;
struct Vector { V position,direction; };
constexpr U count=12;
constexpr U comparisons[]={0,1,2,4,5};
constexpr U army[2]={2,5};
inline U ArmyOf(U j) { return j/4!=0; }
inline U Id(U j) { return (army[ArmyOf(j)]<<20)|j; }
inline U Flags(U i,U j) { return ((i*108517u+j*112539u)^((j+i)*0x73dd885du))>>13; }
inline V Location(U i,U j) {
    if (i%13==0) return {48,0,48};
    auto f=Flags(i,j);
    return {float(8+(f%108))+.5f,float(f%19)*.25f,float(10+(f>>7)%110)+.25f};
}
struct Box { V low,high; };
inline Box Bounds(V p) {
    return {{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
}
inline constexpr Vector choices[]{
    {{ 0,0, 0},{ 32, 0, 32}},
    {{48,2,16},{ 32, 3,  0}},
    {{24,5,24},{  0,-2, 32}},
    {{64,5,64},{-32,-5,  0}},
    {{80,0,80},{ 32, 1, 32}},
    {{48,4,16},{  0,-1, 32}},
    {{ 8,1, 8},{  1, 2,  1}}
};
constexpr U total=sizeof(choices)/sizeof(*choices);
inline U Amount(U i) { return i%19==0 ? 0:(i%17==1 ? 1:total); }
inline bool Enemy(U i) { return i%23!=0; }
inline float Energy(U i,U j) { return i%9==0 ? 0.f:float((i+j)%4)*5; }
inline float Mass(U i,U j) { return i%9==0 ? 0.f:float((i+j)%4)*1.25f; }
inline bool Armed(U i,U j) { return (i*17+j)%5<3; }
inline V Target(placement::Sample& s,U i) {
    return i%4 ? V{float(s.cell.x)+.5f,0,float(s.cell.z)+.25f}:V{8.5f,0,8.5f};
}
inline constexpr const char* init=R"lua(
brain={} other={} group={}
setmetatable(brain,{__index=moho.aibrain_methods})
local trace
function import(name)
    assert(name=='/fixture/filter.lua')
    trace[#trace+1]='import'
    return {allow=function(ox,oz,x,z)
        trace[#trace+1]=table.concat({ox,oz,x,z},',')
        if x==80 then return 0 end
        if x>80 then return nil end
        return x>32 or z>=56
    end}
end
function sample(i)
    trace={}
    local role=i%11==1 and 'Artillery' or i%11==2 and 'Support' or 'Attack'
    local team=({'Enemy','Ally','Neutral'})[1+i%3]
    local cat=({all,even,empty,odd})[1+i%4]
    for n,method in ipairs({'closest','Furthest','HighestValue','LeastDefended','Weakest'}) do
        local p
        if (n+i)%5==1 then
            p=brain:PickBestAttackVector(group,role,team,method,cat,'/fixture/filter.lua','allow')
        elseif (n+i)%5==2 then
            p=brain:PickBestAttackVector(group,role,team,method,cat,'unused','unused',0)
        else
            p=brain:PickBestAttackVector(group,role,team,method,cat)
        end
        trace[#trace+1]=p and table.concat({p.px,p.py,p.pz,p.vx,p.vy,p.vz},',') or 'nil'
    end
    result=table.concat(trace,'|')
end
)lua";
template<class Driver> int Run(int argc,char** argv) {
    Driver driver;
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        occupancy::Query sample(i);
        std::printf("%u ",i);
        driver.Start(sample,i);
        U mask=0;
        for (U movement=0;movement<=10;++movement)
            if (driver.CanReach(movement,Target(sample,i))) mask|=1<<movement;
        std::printf("%x ",mask);
        driver.Place(i);
        for (U compare:comparisons) {
            for (U side:{2,1,0}) {
                U cat=(i+side)%4;
                std::printf("%x,",driver.Best(compare,side,cat));
                Vector attack=driver.Pick(compare,side,cat);
                floats::Print(attack.position);
                floats::Print(attack.direction);
            }
        }
        std::printf(" %s\n",driver.Script(i).c_str());
    }
    return 0;
}
} // namespace aipick
