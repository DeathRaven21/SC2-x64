#pragma once
#include "influence_fixture.h"
#include <string>

namespace aithreat {
using namespace influence;
inline constexpr char init[]=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
local types={'Overall','OverallNotAssigned','Structures','Naval','Land','Air','AntiAir','AntiSurface',
             'StructureAntiAir','StructureAntiSurface','Economy'}
local rates={-2,0,.125,1,1.25}
local insert=table.insert
function sample(i)
    local a=i%4+1
    local p={(i*41)%292-24,6,(i*29)%233-15}
    local q={(i*13)%267-17,-5,(i*9)%202-11}
    local ring=(i%10)-1
    local limit=i%3==0
    local kind=types[i%#types+1]
    local value=(i*541)%12003-332.125
    brain:AssignThreatAtPosition(a,p,value,rates[i%#rates+1],kind)
    if i%7==0 then brain:AssignThreatAtPosition(a,q,-589) end
    if i%5==0 then brain:AssignThreatAtPosition(a,p,888,nil,'air') end
    local tail={}
    if i%4~=1 then tail[1]=kind end
    if i%4==0 or i%4==2 then tail[2]=i%4==0 and 0 or a end
    local at=brain:GetThreatAtPosition(p,ring,limit,unpack(tail))
    local between=brain:GetThreatBetweenPositions(p,q,limit,unpack(tail))
    local high,score=brain:GetHighestThreatPosition(ring,limit,unpack(tail))
    local appends=0
    table.insert=function(t,v)
        appends=appends+1
        insert(t,v)
    end
    local hits=brain:GetThreatsAroundPosition(p,ring,limit,unpack(tail))
    table.insert=insert
    local resultParts={at,between,high.x,high.y,high.z,score,#hits,appends}
    for j,v in ipairs(hits) do
        resultParts[#resultParts+1]=table.concat(v,',')
    end
    local start={p[1],(i*47)%76-16,p[3]}
    local finish={q[1],(i*23)%56-8,q[3]}
    if i%11==0 then finish={start[1],start[2]+.5,start[3]} end
    for _,arc in ipairs({'NoNe','low','High','other arc with long name'}) do
        resultParts[#resultParts+1]=brain:CheckBlockingTerrain(start,finish,arc) and 1 or 0
    end
    result=table.concat(resultParts,'|')
end
)lua";

template<class HeightMap> void Prepare(HeightMap& map) {
    for (int z=0;z<=256;++z) for (int x=0;x<=256;++x) {
        int ridge=x>90 && x<105 ? 36:0;
        map.Data()[z*257+x]=std::uint16_t(ridge*128+(x*x+3*z+z*x)%1536);
    }
    map.UpdateRanges({0,0,256,256});
}

template<class Driver> int Run(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):512;
    Driver d;
    for (int i=0;i<64;++i) for (int a=0;a<4;++a) {
        auto c=d.ScoresAt(i,a);
        for (int k=0;k<10;++k) {
            c.observed[k]=S((k*433+i*i*17+a*91)%107-37);
            c.assigned[k]=S((k*59+i*31+a*a*113)%27);
        }
    }
    for (int i=0;i<n;++i) {
        std::printf("%d %s ",i,d.Script(i).c_str());
        auto c=d.ScoresAt(d.Index({float((i*41)%292-24),6,float((i*29)%233-15)}),i%4);
        for (int k=0;k<10;++k) {
            Show(c.assigned[k]);
            Show(Bits(c.decay[k]));
        }
        if (i%9==0)
            for (int j=0;j<64;++j) d.Decay(j);
        d.Digest();
        std::puts("");
    }
    return 0;
}
} // namespace aithreat
