#pragma once
#include "simarmies_fixture.h"
namespace simsession {
using namespace simarmies;
struct Start : Batch {
    explicit Start(U i):Batch(i) {}
    bool SkipProps() const { return id%3==2; }
    unsigned PropCount() const { return id%4; }
    bool Cheats() const { return id&1; }
    U RequestSource() const { return 7*id+1; }
    U Rounds() const { return id%7; }
    U RequestTarget() const { return id%3 ? ~0u:id; }
    bool Bets() const { return id%4==1; }
    std::string Code() const {
        auto s=Source();
        s+="fail=0 version="+std::to_string(id)+"\n";
        s+="ScenarioInfo.ArmySetup={old=true} ScenarioInfo.Options=options\n";
        s+=R"(
function SetupSession()
    local a=ScenarioInfo.ArmySetup
    result=result .. 's'
    if a.old then result=result .. 'stale' end
    for i=1,4 do
        local team=a['ARMY_'..i]
        if team then
            result=result .. team.ArmyIndex .. team.ArmyName
            team.PlayerName='edited player '..i
        end
    end
    if version%3==0 then
        ScenarioInfo={Options={InitialEnergy=300,InitialResearch=4,InitialMass=510,FogOfWar='explored',PrebuiltUnits='On'}}
    end
    if version%11==3 then badCall() end
end
__blueprints={[18]={AnimSet={'RUN','combo','missing',17,false}}}
function PreloadUnits()
    result=result .. ':p'
    if version%17==4 then badCall() end
    if version%4==0 then return {} end
    if version%4==1 then return {SESSIONUNIT='other'} end
    return {sessionunit=false,SESSIONUNIT=28}
end
function GetPrefetchList()
    result=result .. ':f'
    if version%13==4 then badCall() end
    if version%5==0 then return {} end
    return {
        d3dtextureresource={'t2','t1'},
        scaresource={'ac','aa','ab','ac'},
        batchtexturedata={'aa','aa'},
        scmresource={'m3','m1'},
        otherscmresource={'q','missing','p'},
        otherscaresource={'oa'},
        othertextureresource={'ot'},
        otherbatchtexturedata={'long-batch-texture-name'}
    }
end
function BeginSession()
    result=result .. ':b'
    if version%9==7 then badCall() end
end
function DestroySession()
    result=result .. ':d'
    if version%7==4 then badCall() end
end
)";
        return s;
    }
};
} // namespace simsession
