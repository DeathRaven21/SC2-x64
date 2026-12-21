#pragma once
#include "mapcosts_fixture.h"
#include "simarmies_fixture.h"

namespace freshgame {
using namespace simarmies;
inline std::string ResolvePath(const char* path) {
    if (!std::strcmp(path,"/maps/Graph_3/Graph_3.mapobjs.bdf")) return {};
    return mapcosts::Virtual(path);
}
struct Request : Batch {
    mapcosts::Case map;
    std::string teamOptions,callbacks;
    explicit Request(U i,const mapcosts::Case* terrain=nullptr) : Batch(i) {
        count=i%3+1;
        focusArmy=(i/3)%count;
        if (terrain) map=*terrain;
        else map.GenerateFlat(i%11==0 ? 512:256);
    }
    std::string Setup() const {
        return Init()+Source()+"ScenarioInfo.Options=options globals={} fail=0\n"+teamOptions;
    }
    std::string Script(const char* path) const {
        if (!std::strcmp(path,"/lua/system/saveload.lua")) return "loaded=true";
        Require(!std::strcmp(path,"/lua/simInit.lua"));
        return Setup()+R"(
function SetupSession()
    assert(loaded and ScenarioInfo.ArmySetup.ARMY_1.ArmyIndex==1)
    result='setup:'
end
function PreloadUnits() result=result..'p' return {} end
function GetPrefetchList() result=result..'f' return {} end
function BeginSession()
    result=result..'b'
    finalized=0
    local doomed=newproxy(true)
    getmetatable(doomed).__gc=function() finalized=finalized+1 end
    kept=newproxy(true)
    getmetatable(kept).__gc=function() finalized=finalized+10 end
end
function DestroySession() result=result..'d' end
)"+callbacks;
    }
};
inline const char* Check() {
    return "assert(finalized==1 and kept and result~='') result=result..':'..finalized";
}
} // namespace freshgame
