#pragma once
#include "wreckage_fixture.h"

namespace freshreclaim {
using namespace wreckage;

inline bool suppliedRecords=false;
inline void Inputs(int argc,char** argv) {
    Source(argc,argv);
    if (argc<=4) return;
    Verify(std::string_view(argv[4])=="--input" && argc==5);
    _setmode(_fileno(stdin),_O_BINARY);
    suppliedRecords=true;
}

struct Scene : Trial {
    bool rejected;
    unsigned distance;
    bool ExpectWreck() const { return inputUnits || (!rejected && !NoWreck()); }
    unsigned TickLimit() const { return inputUnits ? 8192:360; }
    explicit Scene(U i):Trial(2*i),rejected(i%13==6),distance(i%3==1 ? 20+i%8:6+i%7) {
        if (!rejected) records.insert(records.find("'FACTORY'"),"'RECLAIMABLE',");
        records.insert(records.find("RULEUCC_Move"),"RULEUCC_Reclaim=true,");
        records.insert(records.find("BuildTime=",records.find("BlueprintId='tank'")),
            "BuildRate=2,BuildableCategory={'STRUCTURE'},MaxBuildDistance=12,ReclaimRate=4,");
        if (suppliedRecords) {
            inputUnits=2;inputProps=1;
            records.clear();
            rejected=false;
            Verify(std::fread(&distance,4,1,stdin)==1 && distance>=4 && distance<=80);
        }
        callbacks+=R"(
function unit:OnCreate()
    if not actor then actor=self
    elseif not builder then builder=self
    else
        created=self
        if prop_reclaimed then self.OnReclaimed=prop_reclaimed end
    end
end
function unit:OnStartReclaim(target)
    result=result..'['..(target==actor and 'U' or 'P')
end
function unit:OnStopReclaim(target) result=result..']' end
function unit:OnReclaimed(by)
    assert(not self:BeenDestroyed())
    assert(self:Destroy()==self and self:BeenDestroyed())
    result=result..(self==actor and 'u' or 'p')
end
function unit:BeingReclaimed() result=result..'r' end
function unit:OnHealthChanged() end
function unit:SetDead(who) result=result..(who==self and 'K' or '?') end
function unit:OnDestroy() result=result..(self==actor and 'D' or 'd') end
)";
        setup+=R"(
prop_reclaimed=methods.prop and methods.prop.OnReclaimed
class.Callbacks={OnReclaimed={Call=function(_,who,by)
    assert(who==actor and by==builder)
    result=result..'u'
end}}
class.CreateReclaimEndEffects=function(by,who)
    result=result..(who==actor and 'V' or 'p')
end
function class:StartReclaimEffects(target)
    result=result..'['..(target==actor and 'U' or 'P')
end
function class:StopReclaimEffects() result=result..']' end
function class:PlayUnitSound(name) result=result..name end
function class:PlayUnitAmbientSound(name) result=result..'+'..name end
function class:StopUnitAmbientSound(name) result=result..'-'..name end
)";
        probe=R"(
assert(not actor:BeenDestroyed() and not builder:BeenDestroyed())
assert(not actor:IsBeingBuilt() and not builder:IsBeingBuilt())
assert(not builder:IsUnitState('Reclaiming'))
local t=GetTerrainType(actor:GetPosition()[1],actor:GetPosition()[3])
t.HeightOffset=.375
function sample()
    local state=builder:IsUnitState('Reclaiming') and 'R' or '.'
    if actor:BeenDestroyed() then state=state..'x'
    elseif actor:IsUnitState('BeingReclaimed') then state=state..'b'
    else state=state..'-' end
    result=result..state
end
)";
    }
};
inline const std::string sample="sample()";
} // namespace freshreclaim
