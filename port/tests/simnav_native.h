#pragma once
#include "simbeat_native.h"
#include "simnav_fixture.h"
#include "../src/moho/NavigationManager.h"
namespace simnav {
using namespace Moho;
struct Native {
    simbeat::Native game;
    NavigationManager manager;
    NavigationAgent* agents[3]{};
    explicit Native(const simbeat::Trial& t,const Map& map) : game(t) {
        auto& paths=manager.Paths();
        std::memcpy(paths.CreateCosts(EPathMoveType(0),w,h),map.costs,sizeof(map.costs));
        paths.InitializeSolvers();
        game.sim.mGroupPlanner=&manager;
        game.sim.mPathGrids=&paths.Grids();
        for (U j=0;j<map.count;++j) {
            Cell p=map.start[j];
            auto& a=manager.CreateAgent({p.x+.5f,p.z+.5f},{1,0});
            a.mCosts=paths.Grids().costs[0];
            a.mSteering.mTurnFirst=false;
            manager.ChangeAgentLayer(a,1);
            agents[j]=&a;
        }
    }
    void Issue(U j,Cell goal,U radius) {
        auto& a=*agents[j];
        auto route=manager.RequestRoute(EPathMoveType(0),a.mCell,{goal.x+.5f,goal.z+.5f},float(radius));
        Check(ApplyRoute(a,route));
    }
    void Advance(U delta) { game.Advance(delta); }
    void Position(U j) {
        auto& a=*agents[j];
        Show(Bits(a.mPosition.x));Show(Bits(a.mPosition.z));
        Show(Pack({a.mCell.x,a.mCell.z}));Show(a.mPositionFlags&3);Show(a.mUnknown28);
        Show(Bits(a.mDirection.x));Show(Bits(a.mDirection.z));Show(Bits(a.mCurrentHeading));
        Show(Bits(a.mSteering.mSpeed));Show(Bits(a.mFacingX));Show(Bits(a.mFacingZ));
        Show(Bits(a.mSteering.mDistanceSquared));Show(a.mSteering.mFlags74&1);
        for (auto& r:a.mRoutes) {
            Show(r?r->State().mFlags18:0);
            Show(r && r->State().mDirections);
        }
    }
};
} // namespace simnav
