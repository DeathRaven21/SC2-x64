#pragma once
#include "bpdata_fixture.h"

namespace stocksim {
// Only stock startup files are mounted by check_siminit.py. For functions
// record callability. The actual Lua tables include callbacks, shared
// tables and a handful of category userdata.
inline constexpr char Validate[]=R"lua(
assert(InitialRegistration==false and type(SetupSession)=='function')
assert(type(BeginSession)=='function' and type(OnCreateArmyBrain)=='function')
assert(type(Sync)=='table' and type(UnitData)=='table')
assert(type(Prefetcher)=='userdata' and type(DefaultPrefetchSet)=='function')
assert(type(moho.entity_methods)=='table' and type(__modules)=='table')
assert(not IsXbox() and __language=='us')
local objects=__serialize_object_for_name
local names=__serialize_name_for_object
for _,k in {'Class','State','StateProxyTag','math.abs','table.insert','bitlib.bor',
            'serialize.tostring','serialize.fromstring','profile.tick','kore.optimizer',
            'kore_io_stdin','kore_io_stdout','kore_io_stderr'} do
    assert(objects[k] and names[objects[k]]==k,k)
end
assert(objects['kore_io_stdin']==io.stdin and objects['kore_io_stdout']==io.stdout)
local function safe(t,depth)
    if depth>24 then error('table nesting limit') end
    local result={}
    for k,v in t do
        local kind=type(v)
        if kind=='table' then result[k]=safe(v,depth+1)
        elseif kind=='function' or kind=='cfunction' then result[k]='<callback>'
        elseif kind=='userdata' then result[k]='<userdata>'
        else result[k]=v end
    end
    return result
end
local modules={}
for k,v in __modules do modules[k]=true end
local roots={Buffs=Buffs,ArmyBonuses=ArmyBonuses,ResearchDefinitions=ResearchDefinitions,
             EffectTemplates=EffectTemplates,Experience=Experience,ResearchExperience=ResearchExperience,
             BuffAffects=BuffAffects,LocSubtitleChannels=LocSubtitleChannels,Modules=modules}
simSummary={categories=table.getsize(categories)}
for k,v in roots do simSummary[k]=table.getsize(v) end
assert(simSummary.Buffs>0 and simSummary.ResearchDefinitions>0 and simSummary.EffectTemplates>0)
simTables=safe(roots,0)
)lua";
inline constexpr char RoundTrip[]=R"lua(
local a={f=Class,v=Vector(4,5,6),lib=math,fn=math.abs,shared=io.stdout}
a.ref=a
local b=serialize.fromstring(serialize.tostring(a))
assert(b.ref==b and b.v.x==4 and b.v.y==5 and b.v.z==6)
assert(b.lib==math and b.fn==math.abs and b.f==Class and b.shared==io.stdout)
)lua";
}
