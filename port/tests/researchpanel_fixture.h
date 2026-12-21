#pragma once
#include "userarmylua_fixture.h"

namespace researchpanel {
using userarmylua::Show;
using userarmylua::Wire;
using userarmylua::U;

struct Plan : userarmylua::Plan {
    U points;
    explicit Plan(U i):userarmylua::Plan(i),points((i*7)%31) {
        focus=i%2;
        tech=11+i%11;
    }
    U Flags(U j) const { return j==0 ? (index/3)&15 : j==1 ? (index/5)&3 : (index/19)&7; }
    U Count(U j) const { return j==1 ? index%3 : unsigned(j==0 && index%7==3); }
    U Completed(U j) const { return (index+j)%5; }
};

constexpr const char* names[]{"alpha","beta","choice"};
constexpr const char* init=R"lua(
ResearchDefinitions={
    alpha={NAME="Alpha",COST=5,PREREQUISITES=" "},
    beta={NAME="Beta",COST=2,PREREQUISITES="alpha",BOOSTS={{COST=7},{COST=9}}},
    choice={NAME="Either",COST=4,PREREQUISITES="  alpha,beta  "}
}
research_layout={UEF_LAND={alpha={col=1,row=2},beta={col=2,row=2},choice={col=3,row=5}}}
frames={up_researched='uDone',down_researched='dDone',up_unresearched='uReady',down_unresearched='dReady',
        up_unavailable='uPoor',down_unavailable='dPoor',up_locked='uLocked',down_locked='dLocked',disabled='off'}
research_grid={sounds={buy='ok',failure='miss'},button_images={pc=frames},
               pc_researchtree={grid_unit_width=56,grid_unit_height=46,element_width=48,element_height=38}}
function doscript(path,env)
    if path=='/lua/sim/Research.lua' then env.ResearchDefinitions=ResearchDefinitions
    elseif path=='/lua/ui/game/research/research_layout.lua' then env.research_layout=research_layout
    else assert(path=='/lua/ui/game/research/research_grid.lua') env.research_grid=research_grid end
end
function read()
    local out={}
    local function add(n) table.insert(out,tostring(n)) end
    add(GetResearchId('missing'))
    add(GetResearchId('ALPHA'))
    add(GetResearchCosts())
    add(IsResearchInProgress())
    for _,name in ipairs({"alpha","beta","choice"}) do
        local id=GetResearchId(name)
        add(id)
        add(GetResearchLevel(id))
        add(IsCompletedResearch(id))
        add(GetCompletedResearchTotal(id))
        add(IsStartedResearch(id))
    end
    result=table.concat(out," ")
end
)lua";

template<class Driver> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Plan plan(i);
        Driver client(plan);
        Show(i);
        client.Read();
        for (U k: {2u,1u,0u,1u,1u,1u,2u}) {
            Show(client.Attempt(k));
            client.Read();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace researchpanel
