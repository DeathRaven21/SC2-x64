#include "stock_skirmish_native.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitNavigation.h"

namespace stocklegs {
using namespace Moho;
using stockskirmish::Script;
using stockskirmish::Require;

Unit& Spawn(lua_State* L,const char* code) {
    Script(L,code);
    lua_getglobal(L,"ship");
    auto& result=*Unit::Require(L,-1);
    lua_pop(L,1);
    return result;
}

void AdvanceTo(Sim& sim,freshproduction::LocalClient& client,Unit& unit,float x,float z,ELayer layer,int id) {
    bool dry=sim.mMap->TerrainHeight(x,z)>sim.mMap->WaterElevation();
    Require(dry==(layer==LAYER_Land),"invalid destination terrain");
    BVIntSet selected;
    selected.Add(unit.GetId().value);
    SUnitCommand order(UNITCOMMAND_Move);
    order.mId=id;
    order.mTarget={STITARGET_Position,{0xf0000000u},{x,sim.mMap->SurfaceHeight(x,z),z}};
    client.send.IssueCommand(selected,order,true,false);
    bool queued=false,crossed=false;
    for (int i=0;i<500;++i) {
        client.Advance();
        bool active=unit.mCommandQueue && unit.mCommandQueue->Front();
        queued|=active;
        if (!crossed && unit.mVariable.mLayer==layer) {
            crossed=true;
            auto p=unit.GetPosition();
            std::printf("cross %d layer %d at %.3f %.3f %.3f\n",sim.mTick,layer,p.x,p.y,p.z);
        }
        if (queued && !active) break;
    }
    auto p=unit.GetPosition();
    std::printf("arrival %d layer %d at %.3f %.3f %.3f queued %d\n",sim.mTick,unit.mVariable.mLayer,p.x,p.y,p.z,queued);
    Require(queued && !unit.mCommandQueue->Front(),"ship movement queue");
    Require(crossed && unit.mVariable.mLayer==layer && std::hypot(x-p.x,z-p.z)<1.f,"shore crossing");
}

void Play(Sim& sim,freshproduction::LocalClient& client) {
    auto* L=sim.mLua;
    auto& ship=Spawn(L,"ship=assert(CreateUnit('ucs0103',1,610,17.5,170))");
    auto& army=*sim.mArmies[0];
    constexpr auto name="CSP_LANDWALKING";
    auto id=army.ResearchId(name);
    auto& data=ship.mUnitVariable;
    auto* agent=ship.mNavigationAgent;
    auto* nav=ship.mNavigator;
    std::printf("started %s %u motion %d path %d layer %d\n",name,id,data.mMovement,data.mPathMove,ship.mVariable.mLayer);
    Require(id!=~0u && !army.ResearchFlag(id,2) && agent && nav && data.mMovement==RULEUMT_Water,"naval research setup");
    auto* costs=AgentCosts(*agent);
    auto* regions=AgentRegions(*agent);
    // Start at the army's completion event. The tech tree and payment are
    // independent of the ship's OnResearchedTechnologyAdded callback.
    army.CompleteResearch(id,*army.GetBrain());
    std::printf("upgraded %s motion %d path %d layer %d\n",name,data.mMovement,data.mPathMove,ship.mVariable.mLayer);
    Require(army.ResearchFlag(id,2) && ship.mNavigationAgent==agent && ship.mNavigator==nav,"replaced navigator");
    Require(data.mMovement==RULEUMT_AmphibiousFloating && data.mPathMove==PMT_Land_Medium_Water_Surface &&
            ship.mVariable.mLayer==LAYER_Water && costs!=AgentCosts(*agent) && regions!=AgentRegions(*agent),
            "research movement type and path grids");
    AdvanceTo(sim,client,ship,642,170,LAYER_Land,119);
    AdvanceTo(sim,client,ship,610,170,LAYER_Water,120);

    auto& later=Spawn(L,"ship=assert(CreateUnit('ucs0103',1,598,17.5,154))");
    auto& upgraded=later.mUnitVariable;
    std::printf("later motion %d path %d layer %d\n",upgraded.mMovement,upgraded.mPathMove,later.mVariable.mLayer);
    Require(upgraded.mMovement==data.mMovement && upgraded.mPathMove==data.mPathMove &&
            later.mVariable.mLayer==LAYER_Water,"subsequent ship research inheritance");
}
} // namespace stocklegs

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    stockskirmish::Match match;
    match.sides={{"ARMY_1",2,1,0,{}},{"ARMY_2",1,2,1,{}}};
    try {
        return stockskirmish::Run(false,stocklegs::Play,nullptr,nullptr,nullptr,false,&match);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        return 1;
    }
}
