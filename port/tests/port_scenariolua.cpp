#include "child_probe.h"
#include "freshscript.h"
#include "scenariolua_fixture.h"
#include "../src/moho/ScenarioLua.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"

namespace scenariolua {
using namespace Moho;
static void Play(Sim& sim,const Trial& d) {
    auto previous=sim.mTick;
    sim.mTick=int(d.tick);
    freshscript::Probe(sim.mLua,d.probe);
    auto* global=sim.mSkirmish;
    Show(global?1:0);
    if (global) Show(unsigned(global->mLandMap) | unsigned(global->mAmphibiousMap)<<8 |
                     unsigned(global->mResearchRequired)<<16 | unsigned(global->mFogOfWar)<<24);
    auto area=sim.mMap->PlayableArea();
    Show(area.x0);Show(area.y0);Show(area.x1);Show(area.y1);
    childprobe::Run(sim.mLua,"childMarker()");
    sim.mTick=previous;
    lua_getglobal(sim.mLua,"elapsed");
    Verify(lua_type(sim.mLua,-1)==LUA_TNUMBER);
    Show(Bits(lua_tonumber(sim.mLua,-1)));
    lua_pop(sim.mLua,1);
    for (char c='0';c<='9';++c) {
        char name[]={'r',c,0};
        lua_getglobal(sim.mLua,name);
        Verify(lua_type(sim.mLua,-1)==LUA_TNUMBER);
        Show(Bits(lua_tonumber(sim.mLua,-1)));
        lua_pop(sim.mLua,1);
    }
    for (char c='1';c<='4';++c) {
        char name[]={'q',c,0};
        lua_getglobal(sim.mLua,name);
        Verify(lua_type(sim.mLua,-1)==LUA_TNUMBER);
        Show(Bits(lua_tonumber(sim.mLua,-1)));
        lua_pop(sim.mLua,1);
    }
    Show(sim.mRandom->mTwister.Next());
    for (auto* army:sim.mArmies) {
        auto pos=army->GetStartPosition();
        Show(Bits(pos.x));Show(Bits(pos.y));Name(army->GetCreateArgument());
    }
    for (const auto& item:sim.mGraphs->Markers(EMarkerType(d.kind))) {
        auto& v=item.mPosition;
        aimarker::Print(v.x,v.y,v.z);Name(item.mName.c_str());
    }
}
} // namespace scenariolua

int main(int argc,char** argv) {
    return freshscript::Cases<scenariolua::Trial,Moho::ScenarioLuaBindings>(argc,argv,scenariolua::Play);
}
