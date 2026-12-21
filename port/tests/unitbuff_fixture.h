#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace unitbuff {
using U=std::uint32_t;
inline constexpr char init[]=R"lua(
brain,other,attackManager={},{},{}
local mt={__index=moho.entity_methods}
actor,plain,product=setmetatable({},mt),setmetatable({},mt),{}
arms,weapons={{},{}},{{},{}}
arm0,arm1,w0,w1=arms[1],arms[2],weapons[1],weapons[2]
__blueprints={{},{},{}}
local function id(v,t)
    for j=1,#t do if v==t[j] then return j end end
    assert(v==nil)
    return "-"
end
function sample(i)
    local flags={true,false,0,1,"",{}}
    assert(select('#',unit_methods.SetBuilderAutoRepair(actor,flags[i%7+1]))==0)
    assert(select('#',unit_methods.BuildManipulatorsSetEnabled(actor,flags[(i+1)%7+1]))==0)
    assert(select('#',unit_methods.SetAttackerEnableState(actor,flags[(i+4)%7+1]))==0)
    if i%3~=1 then
        assert(select('#',unit_methods.SetAttackerEnabled(actor,flags[(i+3)%7+1]))==0)
    end
    local choice={0,1,'1',-1,1.75,'Turret','turret','unknown',false,7,0.5}
    local slot=choice[math.mod(i+math.floor(i/96),12)+1]
    local set,reset=unit_methods.SetWeaponTargetPriorities,unit_methods.ResetWeaponTargetPriorities
    assert(select('#',set(actor,{catA,catB,catA}))==0)
    local mode=math.mod(math.floor(i/12),8)
    if mode==0 then assert(select('#',reset(actor,slot))==0)
    elseif mode==1 then assert(select('#',set(actor,{catB},slot))==0)
    elseif mode==2 then set(actor,false,slot)
    elseif mode==3 then set(actor,{},slot)
    elseif mode==4 then reset(actor)
    elseif mode==5 then reset(actor,true,slot)
    elseif mode==6 then reset(actor,nil,slot)
    else set(actor,{catB,catA},slot,'extra') end
    local boost=(i%31-8)*0.0625
    if i%7==1 then boost=tostring(boost) end
    if i%7==3 then boost=nil end
    assert(select('#',unit_methods.SetExperienceGainMultiplier(actor,boost))==0)
    assert(select('#',unit_methods.SetUnSelectable(actor,flags[(i+2)%7+1]))==0)
    assert(select('#',unit_methods.SetDoNotTarget(actor,flags[(i+3)%7+1]))==0)
    assert(select('#',actor:SetRegenRate(boost))==0)
    assert(select('#',plain:SetRegenRate(8-i*0.25))==0)
    assert(select('#',unit_methods.SetRegenRate(actor,boost))==0)
    if i%3==0 then assert(select('#',unit_methods.RevertRegenRate(actor))==0) end
    assert(select('#',unit_methods.SetShieldCurrentValue(actor,boost))==0)
    assert(select('#',unit_methods.SetShieldMaxValue(actor,i*0.25-3))==0)
    assert(select('#',unit_methods.GetShieldCurrentValue(actor))==1)
    assert(select('#',unit_methods.GetShieldMAxValue(actor))==1)
    assert(select('#',unit_methods.GetFocusUnit(actor))==1)
    local target=unit_methods.GetFocusUnit(actor)
    local label=target==product and "product" or target==actor and "self" or tostring(target)
    result=tostring(actor:IsDeadForever()).." "..tostring(plain:IsDeadForever()).." "..label
    result=result.." "..unit_methods.GetShieldCurrentValue(actor).." "..unit_methods.GetShieldMAxValue(actor)
    assert(select('#',unit_methods.GetRallyPoint(actor))==1)
    assert(select('#',unit_methods.GetAttacker(actor))==1)
    assert(select('#',unit_methods.GetTargetEntity(actor))==1)
    result=result.." atk"..id(unit_methods.GetAttacker(actor),{attackManager})
        .." target"..id(unit_methods.GetTargetEntity(actor),{actor,plain,product})
    local rally=unit_methods.GetRallyPoint(actor)
    if rally then
        assert(type(rally)=='table' and type(getmetatable(rally))=='table')
        result=result..' ['..rally[1]..','..rally[2]..','..rally[3]..']'
    else result=result.." nil" end
    local a={0,1,"1",0.5,1.75,false,{},-0.875,4294967296}
    local w={0,1,2,-1,3,1.5,"Turret","turret","1","2",false,{},4294967296,1e38}
    local b={"Turret","turret","1",1,"Dummy","absent","A_Very_Long_Label"}
    local index=a[i%10+1]
    if i%11==0 then
        result=result.." "..id(unit_methods.GetBuildArmManipulator(actor),arms)
    else
        assert(select('#',unit_methods.GetBuildArmManipulator(actor,index))==1)
        result=result.." "..id(unit_methods.GetBuildArmManipulator(actor,index),arms)
    end
    local key=w[i%15+1]
    assert(select('#',unit_methods.GetWeapon(actor,key))==1)
    result=result.." "..unit_methods.GetWeaponCount(actor).." "..id(unit_methods.GetWeapon(actor,key),weapons)
    local label=b[math.floor(i/5)%#b+1]
    assert(select('#',unit_methods.GetUnitWeaponBlueprint(actor,label))==1)
    result=result.." "..id(unit_methods.GetUnitWeaponBlueprint(actor,label),__blueprints)
end
)lua";

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        U lo=i*0x391ad7abu;
        U hi=((i*0x14b14451u)&~(1u<<19))|((i&4u)<<17);
        d.Run(i,i&1u,(i>>1)&1u,lo,hi);
    }
    return 0;
}
} // namespace unitbuff