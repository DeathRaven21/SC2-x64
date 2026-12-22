#pragma once
#include "summarymenu_fixture.h"
#include <string>

namespace summarynext {
using summarymenu::U;
using summarymenu::Check;
constexpr const char* factions[]{"Tutorial","UEF","Illuminate","Cybran"};
constexpr auto initial="unchanged_when_exhausted";
constexpr char setup[]=R"lua(
function import(path)
    assert(path=='/lua/ui/campaign/campaignmanager.lua')
    return manager
end
local factions={'Tutorial','UEF','Illuminate','Cybran'}
function Prepare(i)
    local sequence={}
    manager={campaignSequence=sequence}
    campaign={}
    for j=1,4 do
        local faction=factions[j]
        local ops={}
        local history={}
        if (j+i)%23~=10 then sequence[faction]=ops end
        if (j+i)%17~=11 then campaign[faction]=history end
        for n=1,8 do
            local id=faction..'_Op'..n
            if i%3==1 then id=id..'_the_long_mission' end
            if (n+i)%11~=9 then ops[n]=id end
            local key=id
            if i%13==6 then key=string.lower(id) end
            if (n+j+i)%19~=11 then
                history[key]={allPrimary=({true,true,true,false,0,'false'})[(i+n+j)%7+1]}
            end
        end
    end
    if i%31==8 then campaign=nil end
    if i%37==18 then manager=nil end
end
)lua";

struct Trial {
    U i;
    std::string Current() const {
        std::string result=factions[(i/8)%4];
        result+="_Op"+std::to_string(1+i%8);
        if (i%3==1) result+="_the_long_mission";
        if (i%13==2) result[0]=char(result[0]+32);
        if (i%17==7) result="unlisted";
        return result;
    }
    std::string Init() const { return "Prepare("+std::to_string(i)+")"; }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver driver;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::string out(initial);
        bool success=driver.Next(t,out);
        std::printf("%u %s %d %s\n",i,t.Current().c_str(),success,out.c_str());
    }
    return 0;
}
} // namespace summarynext
