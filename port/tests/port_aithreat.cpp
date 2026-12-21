#include "ai_brain_lua.h"
#include "influence_host.h"
#include "../src/moho/HeightMap.h"
#include "aithreat_fixture.h"
#include <windows.h>

namespace aithreat {
using namespace aibrain64;
struct Native : Host,influence::Map {
    Vm game{*this};
    HeightMap heights{256,256};
    STIMap terrain{heights};
    Native() {
        Prepare(heights);
        game.Describe("CheckBlockingTerrain","AssignThreatAtPosition",true);
        game.Initialize(init);
        sim.mMap=&terrain;
        sim.mArmies={&game.army,nullptr,nullptr,nullptr};
        game.army.SetStartPosition({125,39});
        Require(terrain.SetPlayableArea({35,32,192,143}));
        Init(sim,game.army);
    }
    ~Native() {
        game.army.mInfluenceMap=nullptr;
        aibrain64::Run(game.vm,R"lua(
            local ok,message=pcall(brain.GetThreatAtPosition,brain,{0,1,2},1,true)
            assert(not ok and string.find(message,'influence map'))
        )lua");
    }
    std::string Script(int i) {
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        return Result(game.vm);
    }
    void Digest() {
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto v:digest) Show(v);
    }
};
} // namespace aithreat

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aithreat::Run<aithreat::Native>(argc,argv);
}
