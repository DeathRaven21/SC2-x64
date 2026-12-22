#include "AiStrategyVector.h"
#include "AiMarker.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "Platoon.h"
#include "PlatoonNavigation.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransport.h"
#include "Sim.h"
#include "SimArmy.h"
#include <algorithm>
#include <cmath>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
double DistanceXZ(const Vec& a,const Vec& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return std::sqrt(double(x*x+z*z));
}
} // namespace

void AiSkirmishStrategicManager::AttackRoute(CPlatoon& platoon,std::vector<Vec>& path) {
    if (!mBrain->mCurrentEnemy) return;
    auto& sim=*mBrain->mSim;
    auto& army=*mBrain->mArmy;
    auto layer=platoon.MovementLayer();
    auto type=PlatoonPathMove(platoon);
    if (type==PMT_Invalid || !sim.mGraphs || !sim.mMap) return;
    const auto& graphs=*sim.mGraphs;
    int range=int(std::max(2.f,platoon.MaxRange()));
    bool land=layer=="Land",water=layer=="Water",air=layer=="Air";
    bool transports=land && PlatoonCanUseTransports(platoon);
    bool ignoreDistance=air;
    std::string graph;
    if (land) {
        graph="LandGraph";
        ignoreDistance=PlatoonCanUseTransports(platoon);
    } else if (air) graph="AirGraph";
    else if (water) graph="NavalGraph";
    else if (layer=="Amphibious") {
        graph=graphs.HasGraph("AmphibiousGraph")?"AmphibiousGraph":"LandGraph";
        ignoreDistance=PlatoonCanUseTransports(platoon);
    }
    auto* influence=army.GetInfluenceMap();
    auto origin=PlatoonPosition(platoon);
    auto start=TruncatedCell(origin);
    auto route=[&](const Vec& goal,float weight) {
        auto last=graphs.NearestNodeToward(graph,goal,origin);
        auto first=graphs.NearestNodeToward(graph,origin,goal);
        float distance=0.f;
        graphs.FindPath(graph,path,distance,first,last,influence,
                        air?THREATTYPE_StructureAntiAir:THREATTYPE_StructureAntiSurface,weight);
        path.push_back(goal);
    };

    // A nearby resource expansion has priority. This branch leaves the last
    // ranked candidates and attack origin intact, even on direct paths.
    if (!water && draw::CompareVectorBytes(mClearExpansionPosition,{}) &&
        DistanceXZ(mClearExpansionPosition,origin)<150.) {
        auto cell=TruncatedCell(mClearExpansionPosition);
        AdjustPathCell(sim,type,cell,254,range);
        auto goal=WorldSurfacePoint(*sim.mMap,cell);
        if (PathConnected(sim,type,start,cell) || transports) {
            path.clear();
            route(goal,graphs.mGraphDistance);
            return;
        }
    }

    AiMarkerUtility::List markers;
    for (auto k:{MARKERTYPE_MassMarker,MARKERTYPE_DefensivePoint,MARKERTYPE_ExpansionMarker,
                 MARKERTYPE_BaseMarker,MARKERTYPE_PathNode}) graphs.Append(k,markers);
    if (!land) {
        graphs.Append(MARKERTYPE_WaterMarker,markers);
        graphs.Append(MARKERTYPE_NavalArea,markers);
    }

    int enemy=int(mBrain->mCurrentEnemy->mConstant.mIndex);
    mAttackTargets.clear();
    std::vector<AttackTarget> options;
    if (!water && mTeam) {
        unsigned antiAir=platoon.Threat(THREATTYPE_Land)<platoon.Threat(THREATTYPE_Air);
        for (auto& alert:mTeam->Threats(army)) {
            if (alert.army==army.mConstant.mIndex || alert.air!=antiAir) continue;
            auto cell=TruncatedCell(alert.position);
            bool connected=PathConnected(sim,type,start,cell);
            bool adjusted=AdjustPathCell(sim,type,cell,254,20);
            if (!connected && !adjusted) continue;
            float distance=air?0.f:float(DistanceXZ(alert.position,origin));
            strategy_vector::Append(options,{alert.position,alert.priority,distance,alert.magnitude});
        }
    }
    for (const auto& marker:markers) {
        auto cell=TruncatedCell(marker.mPosition);
        AdjustPathCell(sim,type,cell,254,range);
        bool connected=PathConnected(sim,type,start,cell);
        if (water && !connected && FindWaterCell(sim,cell,range)) {
            AdjustPathCell(sim,type,cell,254,range);
            connected=PathConnected(sim,type,start,cell);
        }
        if ((!connected && !transports) || !influence) continue;
        auto point=WorldSurfacePoint(*sim.mMap,cell);
        auto total=[&](EThreatType kind) {
            return influence->ThreatAt(point,1,true,kind,ALLIANCE_Enemy);
        };
        auto priority=float(influence->ThreatAt(point,1,true,THREATTYPE_Economy,enemy));
        auto economy=total(THREATTYPE_Economy);
        float distance=float(DistanceXZ(origin,point));
        std::int16_t opposing,own;
        if (air) {
            opposing=std::int16_t(total(THREATTYPE_AntiAir)+total(THREATTYPE_StructureAntiAir));
            own=std::int16_t(platoon.Threat(THREATTYPE_Air)+platoon.Threat(THREATTYPE_Land));
        } else if (!land) {
            opposing=total(THREATTYPE_AntiSurface);
            own=platoon.Threat(THREATTYPE_Naval);
        } else {
            opposing=std::int16_t(total(THREATTYPE_AntiSurface)+total(THREATTYPE_StructureAntiSurface));
            own=platoon.Threat(THREATTYPE_Land);
        }
        float threat=float(opposing-own);
        if (mBrain->mVictoryCondition=="demoralization") {
            const auto& commanders=sim.mRules->LookupCategory("COMMAND");
            if (mBrain->GetNumUnitsAroundPoint(commanders,point,50.f,ALLIANCE_Enemy)>0 && threat<=0.f)
                priority=float(economy*10);
        } else if (priority<=0.f && economy>0) priority+=float(economy)*.1f;
        if (priority<=0.f) continue;
        if (ignoreDistance) distance=0.f;
        else if (distance<75.f && threat>0.f) priority=1000.f;
        strategy_vector::Append(options,{point,priority,distance,threat});
    }

    path.clear();
    if (options.empty()) return;
    RankTargets(options,int(options.size()));
    mAttackOrigin=origin;
    auto& goal=options.front().position;
    if (!graphs.HasGraph(graph)) path.push_back(goal);
    else route(goal,air?15.f:5.f);
}
} // namespace Moho
