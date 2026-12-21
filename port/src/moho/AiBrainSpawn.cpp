#include "AiBrainLuaInternal.h"
#include "BuildOccupancy.h"
#include "CreationSite.h"
#include "GameRules.h"
#include "GridLine.h"
#include "PathObstacles.h"
#include "StructureObstacle.h"
#include "MassInfo.h"
#include "SimResources.h"
#include "SimSpawn.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho::ai_lua {
namespace {
struct CreationQuery {
    Sim* sim;
    SimArmy& army;
    SCoordsVec2 center;
    RUnitBlueprint* bp;

    CreationQuery(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host)
        : sim(host.Simulation(L,brain)),army(Army(brain)),
          center{LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()},
          bp(sim && sim->mRules ? sim->mRules->FindUnit(RResId(String(L,2))) : nullptr) {}

    Unit* Create(const gpg::Vector3& position,int mode) const {
        if (!sim->mSpawn) throw LuaRuntimeError("simulation has no unit creation service");
        return sim->mSpawn->CreateUnit(SUnitCreationData(army,*bp,{{1,0,0,0},position},mode));
    }
};

int CreateUnitNearSpot(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {
    CreationQuery q(L,brain,host);
    Unit* result=nullptr;
    if (q.bp && q.sim->mOccupancy) {
        auto pos=q.army.GetStartPosition();
        unsigned x=unsigned(RoundToInt(pos.x)),z=unsigned(RoundToInt(pos.y));
        gpg::Rect2i area{int(x-5),int(z-5),int(x+5),int(z+5)};
        const auto& grid=*q.sim->mOccupancy;
        const auto& fp=q.bp->mFootprint;

        struct ClearSite {
            const BuildOccupancy& grid;
            const SFootprint& fp;
            gpg::Rect2i area;
            PathObstacles* paths=nullptr;
            ~ClearSite() {
                grid.MarkFootprint(fp,area,false);
                if (paths) paths->Remove({std::int16_t(area.x0),std::int16_t(area.y0)});
            }
        } clear{grid,fp,area};
        grid.MarkFootprint(fp,area,true);
        if (ApplyStructureObstacle(*q.sim,*q.bp,area))
            clear.paths=q.sim->mPathGrids->obstacles;
        if (FindCreationSite(*q.sim,*q.bp,fp,q.center,1,true,true,true,&host.Arguments()))
            result=q.Create({q.center.x,0,q.center.z},0);
    }
    if (result) Push(L,result->GetLuaObject());
    else lua_pushnil(L);
    return 1;
}

int CreateResourceBuildingNearest(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {
    CreationQuery q(L,brain,host);
    if (q.bp && q.sim->mResources && q.sim->mMap && brain.mSim && brain.mSim->mRules) {
        const auto& hydro=brain.mSim->mRules->LookupCategory("HYDROCARBON");
        auto kind=hydro.mSet.Contains(unsigned(q.bp->mBlueprintOrdinal))
            ? RESTYPE_Hydrocarbon:RESTYPE_Mass;
        MassList candidates;
        for (const auto& deposit:q.sim->mResources->Deposits()) {
            if (deposit.type!=kind) continue;
            const auto& r=deposit.area;
            float x=float(int(unsigned(r.x0)+unsigned(r.x1)))*.5f;
            float z=float(int(unsigned(r.y0)+unsigned(r.y1)))*.5f;
            float dx=q.center.x-x,dz=q.center.z-z;
            candidates.push_back({{x,z},dx*dx+dz*dz});
        }
        SortMassInfo(candidates);
        for (auto& candidate:candidates) {
            auto p=candidate.position;
            if (!brain.CanBuildStructureAt({p.x,0,p.z},*q.bp,EAlliance(3),0,&host.Arguments())) continue;
            auto pos=q.bp->mFootprint.Position(*q.sim->mMap,p);
            if (auto* unit=q.Create(pos,1)) {
                Push(L,unit->GetLuaObject());
                return 1;
            }
            // Cap refusal falls through to the next matching deposit.
        }
    }
    lua_pushnil(L);
    return 1;
}
} // namespace

const LuaBinding creationQueries[]{
    {"CreateUnitNearSpot","brain:CreateUnitNearSpot(unitName, posX, posY)",Method<CreateUnitNearSpot>},
    {"CreateResourceBuildingNearest","brain:CreateResourceBuildingNearest(structureName, posX, posY)",
        Method<CreateResourceBuildingNearest>}
};
} // namespace Moho::ai_lua
