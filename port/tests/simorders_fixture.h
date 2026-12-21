#pragma once
#include "freshproduction_fixture.h"

namespace simorders {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe,control,finish,transport,production,ability;
    bool Enabled(U j) const { return (order+j)%4!=1 && order%7!=2; }
    const char* capture="assert(select('#',IssueCapture(actors,actors[3]))==0)";
    const char* silos="assert(select('#',IssueSiloBuildNuke({actors[3],actors[2],actors[1],actors[2]}))==0)";
    U count=3,caps[6]{9,9,9,9,9,9};
    explicit Trial(U i):Plan(i,false,nullptr) {
        if (i&128) count=6;
        if (i&256) {
            records.insert(records.find("RULEUCC_Move=true"),"RULEUCC_Transport=true,");
            const char mobile[]="Categories={'LAND','MOBILE'}";
            records.replace(records.find(mobile),sizeof(mobile)-1,
                            "Categories={'LAND','MOBILE','TRANSPORTATION'}");
        }
        for (U j=0;j<count;++j) if ((i+j)%4)
            caps[j]|=0x08003514; // attack, patrol, transport, nuke, teleport, ferry, escort
        records.insert(records.find("Categories={'LAND','MOBILE'")+sizeof("Categories={")-1,
                       "'CAPTURE','RECLAIMABLE',");
        for (U j=0;j<count;++j) if ((i+j)%3) caps[j]|=0x004800c0; // interactions
        if (i&4) records.insert(records.find("'STRUCTURE','FACTORY'"),"'PODSTAGINGPLATFORM',");
        for (U j=0;j<count;++j) if ((i+j)%5) caps[j]|=0x00800200; // dock and call transport
        if (i&8) caps[1]&=~1u;
        if (i&16) caps[2]&=~8u;
        if (i&32) caps[0]=0;
        callbacks+=R"(
actors={}
expired={}
function unit:OnCreate() actors[#actors+1]=self end
)";
        probe="local i="+std::to_string(i)+R"(
local f,a,b=actors[1],actors[2],actors[3]
assert(f and a and b)
local units=({{b,a,a,f},{f},{b},{},{a},{a,b,f},{a,a,b},{b,a}})[i%8+1]
if actors[6] then units={actors[6],a,actors[4],b,actors[5],f,b} end
local p={35+i%9,2.5,58+i%7}
local target=({p,{'12','0.375','44'},f,{1,2},{1,2,3,4},false,{},p})[math.floor(i/8)%8+1]
local function single(...)
    assert(select('#',...)==1)
    local c=...
    result=result..'/'..type(c)
    if not c then return end
    local u=GetTargetUnit(c)
    local pos=GetTargetPosition(c)
    assert(select('#',GetTargetUnit(c))==1 and select('#',GetTargetPosition(c))==1)
    result=result..(u==f and 'f' or u==a and 'a' or u==b and 'b' or u==nil and '-' or '?')
    result=result..string.format('[%g,%g,%g]',pos[1],pos[2],pos[3])
    for _,kind in ipairs({'Move','Attack','AggressiveMove','UNITCOMMAND_Move','move','Missing'}) do
        local ok,matched=pcall(IsCommand,c,kind)
        result=result..(ok and (matched and 'Y' or 'N') or 'E')
    end
end
assert(not pcall(IsCommand,f,'Move'))
assert(not pcall(GetTargetUnit,expired))
assert(not pcall(GetTargetPosition,expired))
assert(not pcall(GetTargetPosition,{}))
if i%4==1 then
    local ok,message=pcall(IssueMove,{{}},p)
    assert(not ok and string.find(message,'Expected a game object.',1,true))
end
single(IssueMove(units,target))
single(IssueMove(units,p))
local guard=({f,b,a,p,{1,2},false,{1,2,3,4},f})[math.floor(i/5)%8+1]
assert(select('#',IssueGuard(units,guard))==0)
assert(select('#',IssueGuard(units,nil))==0)
single(IssueMoveOffFactory(units,p))
single(IssueAggressiveMove(units,target))
single(IssueAttack(units,target))
single(IssueAttack(units,p))
for _,issue in ipairs({IssueEscort,IssueNuke,IssueTeleport,IssuePatrol,IssueFerry,IssueTeleportToBeacon}) do
    assert(select('#',issue(units,guard))==0)
    assert(select('#',issue(units,p))==0)
end
local angle=({-180,0,90,53.25,'17.5',false,270,-.5})[math.floor(i/4)%8+1]
single(IssueFormMove(units,target,'GrowthFormation',angle))
single(IssueFormAggressiveMove(units,p,false,angle))
assert(select('#',IssueFormAttack(units,guard,'',angle))==0)
assert(select('#',IssueFormPatrol(units,target,0,angle))==0)
assert(not pcall(CoordinateAttacks,{expired}))
assert(not pcall(CoordinateAttacks,{b}))
local c1,c2,c3=IssueMove(actors,p),IssueMove(actors,p),IssueFormMove(actors,p,'',-90)
if c1 and c2 and c3 then
    assert(select('#',CoordinateAttacks({c1,c2,c3,c1}))==0)
    assert(select('#',CoordinateAttacks({c3}))==0)
end
for _,issue in ipairs({IssueRepair,IssueSacrifice,IssueReclaim,IssueCapture}) do
    assert(select('#',issue(units,f))==0)
    assert(select('#',issue(actors,b))==0)
    assert(select('#',issue({b},b))==0)
    local ok=pcall(issue,units,{})
    result=result..(ok and '/n' or '/e')
end
assert(select('#',IssueScript(units,{TaskName='Synthetic',Index=i,Value=1.5}))==0)
assert(select('#',IssueScript({f,a},'probe'))==0)
)";
        transport="local i="+std::to_string(i)+R"(
local f,a,b=actors[1],actors[2],actors[3]
local candidates=({{a,a,b},{},{b,f},{a},actors})[i%5+1]
local p={32+i%9,.125,56+i%8}
local target=({p,f,{},b,{false,false,false}})[i%5+1]
assert(select('#',IssueTransportLoad(candidates,a))==0)
assert(select('#',IssueTransportLoad(actors,f))==0)
assert(select('#',IssueTransportUnload(candidates,target))==0)
assert(select('#',IssueTransportUnload(actors,p))==0)
assert(select('#',IssueTransportUnloadSpecific({},nil,nil))==0)
assert(select('#',IssueTransportUnloadSpecific(actors,categories.FACTORY,p))==0)
assert(select('#',IssueTransportUnloadSpecific(actors,categories.MOBILE,target))==0)
assert(select('#',IssuePodDock(candidates,f))==0)
assert(select('#',IssuePodDock(actors,f))==0)
)";
        control="local i="+std::to_string(i)+R"(
local f,a,b=actors[1],actors[2],actors[3]
local function none(...) assert(select('#',...)==0) end
local units=({{b,a,a,f},{f},{b},{},{a},{a,b,f},{a,a,b},{b,a}})[i%8+1]
local p={35+i%9,2.5,58+i%7}
assert(IsCommandDone(expired))
assert(IssueMove({expired},p)==nil)
assert(not pcall(IsCommandDone,{}))
assert(not pcall(IsCommandDone,f))
local function status(c)
    if not c then return '-' end
    return IsCommandDone(c) and 'D' or 'L'
end
local function rally(...)
    savedRally=...
    result=result..' R'..select('#',...)..status(savedRally)
end
rally(IssueFactoryRallyPoint(units,i%2==0 and p or a))
none(IssueFactoryAssist(units,b))
local function dive(...)
    assert(select('#',...)==1)
    savedDive=...
    result=result..' D'..status(savedDive)
end
dive(IssueDive(units))
none(IssuePause(units))
none(IssueStop(units))
none(IssueKillSelf(units))
none(IssueDestroySelf(units))
)";
        // A factory and two mobile actors can all build the same tank. The
        // distance test still chooses just one participant for a site.
        records.insert(records.find("'CAPTURE','RECLAIMABLE'"),"'ENGINEER',");
        records.insert(records.find("BuildTime="),"BuildRate=2,BuildableCategory={'MOBILE'},");
        records.insert(records.find("UseInitialRally=true"),"UpgradesTo='tank',");
        records.insert(records.find("CommandCaps={"),"SeedUnit='factory',");
        production="local i="+std::to_string(i)+R"(
local f,a,b=actors[1],actors[2],actors[3]
local function none(...) assert(select('#',...)==0) end
local units=({{b,a,a,f},{f},{b},{},{a},actors,{a,a,b},{b,a}})[i%8+1]
local x=64+i%7*4
local z=64+i%5*6
local p={x+(i%9)*2.5,.625,z+10}
local cells={{x,z},{x+1,z+3},{-33.25,65538},{'17',-32768}}
local id=({'tank','TaNk','unregistered',false,107,'tank'})[math.floor(i/4)%6+1]
local qty=({3,0,'2',-1,false,1.75})[i%6+1]
none(IssueBuildMobile(units,i%3==1 and a or p,id,cells))
none(IssueBuildMobile(actors,p,'tank',cells))
none(IssueBuildMobile(actors,p,'tank',{{1,2}}))
none(IssueBuildMobile(units,b,'tank'))
none(IssueBuildFactory(units,id,qty))
none(IssueBuildFactory({f},'tank',2))
none(IssueBuildFactory({f},'tank'))
none(IssueUpgrade(units,id))
none(IssueUpgrade({f},'tank'))
none(IssueUpgrade({f},'tank'))
)";
        ability="local i="+std::to_string(i)+R"(
local f,a,b=actors[1],actors[2],actors[3]
local function status(...)
    assert(select('#',...)==1)
    local c=...
    result=result..' A'..type(c)
    if c then assert(not IsCommandDone(c)) end
end
local p={45.25,.5,29+i%11}
local target=({f,p,a,{1,2},false,b})[i%6+1]
status(IssueAbility(actors,target,'ALpha'))
status(IssueAbility({b,f,a,b},p,'alpha'))
status(IssueAbility({a},p,'slot'))
status(IssueAbility({},b,'alpha'))
status(IssueAbility(actors,p,991))
status(IssueAbility({f},nil,'Alpha'))
)";
        finish=R"(
assert(select('#',IssueClearFactoryCommands(actors))==0)
assert(select('#',IssueClearCommands(actors))==0)
if savedDive then result=result..' E'..tostring(IsCommandDone(savedDive)) end
if savedRally then result=result..' F'..tostring(IsCommandDone(savedRally)) end
)";
    }
};
} // namespace simorders
