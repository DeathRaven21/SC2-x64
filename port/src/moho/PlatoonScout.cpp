#include "PlatoonScout.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "GameSort.h"
#include "InfluenceMap.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
float DistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}

// The original compares observations only when the timestamps differ by
// more than 300 ticks. Keep its insertion and partition order even for
// chains of observations spanning more than one such interval.
struct EarlierObservation {                                                  // 0x965990
    gpg::Vector3 origin;
    bool operator()(const AiSkirmishIntelData& a,const AiSkirmishIntelData& b) const {
        if (a.mRadar<b.mRadar && b.mRadar-a.mRadar>300) return true;
        if (a.mRadar>b.mRadar && a.mRadar-b.mRadar>300) return false;
        if (a.mLOS<b.mLOS && b.mLOS-a.mLOS>300) return true;
        if (a.mLOS>b.mLOS && a.mLOS-b.mLOS>300) return false;
        float d=DistanceSquared(a.mPosition,origin);
        if (d<100.f) return false;
        float other=DistanceSquared(b.mPosition,origin);
        return other<100.f || d<other;
    }
};

bool Reached(CPlatoon& platoon,const gpg::Vector3& goal) {
    constexpr gpg::Vector3 zero{};
    return std::memcmp(&goal,&zero,sizeof(goal))==0 ||
        DistanceSquared(PlatoonPosition(platoon),goal)<100.f;
}

int Scout(CPlatoon& platoon,gpg::Vector3& goal,bool air) {
    if (!Reached(platoon,goal) && !platoon.Idle()) return 30;
    auto* graphs=platoon.mSim->mGraphs;
    auto* army=platoon.mArmy;
    auto* brain=army->GetBrain();
    auto* manager=brain?brain->GetStrategicManager():nullptr;
    if (!manager) throw std::logic_error("scout requires a strategic manager");
    const char* graph=air?"AirGraph":"LandGraph";
    if (!air && platoon.MovementLayer()=="Amphibious" && graphs && graphs->HasGraph("AmphibiousGraph"))
        graph="AmphibiousGraph";
    goal=SelectScoutPoint(*manager,platoon);
    if (Reached(platoon,goal)) {
        auto* base=platoon.mSkirmishBase;
        if (!base) throw std::logic_error("scout requires a home base");
        auto home=base->mPosition;
        MovePlatoon(platoon,home,false,false,AllAssignedSquads,true);
        auto* pool=army->FindPlatoon("ArmyPool");
        if (!pool) throw std::logic_error("scout requires ArmyPool");
        platoon.TransferTo(*pool);
        return kTaskDone;
    }

    std::vector<gpg::Vector3> path;
    if (graphs && graphs->HasGraph(graph)) {
        auto from=graphs->NearestNode(graph,PlatoonPosition(platoon));
        auto to=graphs->NearestNode(graph,goal);
        float length=0;
        graphs->FindPath(graph,path,length,from,to,army->GetInfluenceMap(),
                         air?THREATTYPE_AntiAir:THREATTYPE_AntiSurface,50.f);
        if (!path.empty()) path.push_back(goal);
    }
    // Land scouts leave their queues alone without a graph route. Only
    // air scouts issue a direct order when the graph produced no path.
    if (path.empty() && air) {
        StopPlatoon(platoon,AllAssignedSquads);
        MovePlatoon(platoon,goal,false,false,AllAssignedSquads,true);
    } else if (!path.empty()) {
        StopPlatoon(platoon,AllAssignedSquads);
        for (auto& point:path) MovePlatoon(platoon,point,false,false,AllAssignedSquads,true);
    }
    return 30;
}
} // namespace

void SortScoutPoints(std::vector<AiSkirmishIntelData>& points,const gpg::Vector3& origin,int budget) {
    GameSort(points.begin(),points.end(),budget,EarlierObservation{origin});
}

gpg::Vector3 SelectScoutPoint(AiSkirmishStrategicManager& manager,CPlatoon& platoon) {
    auto& points=manager.mScoutPoints;
    if (points.empty() || !manager.NeedScouting(20)) return {};
    platoon.MovementLayer();
    SortScoutPoints(points,PlatoonPosition(platoon),int(points.size()));
    return points.front().mPosition;
}

int PlatoonAirScoutTask::Execute() {
    return Scout(*mPlatoon,mDestination,true);
}

PlatoonLandScoutTask::PlatoonLandScoutTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto* attack=mPlatoon->GetSquad(SQUADCLASS_Attack);
    if (!attack || !mSim->mRules) throw std::logic_error("land scout requires attack squad and game rules");
    attack->mTargetPriorities={mSim->mRules->ParseCategory("MASSEXTRACTION")};   // 0x8d57d0
}

int PlatoonLandScoutTask::Execute() {
    if (auto* target=mTarget.Get();target && !target->IsDead()) return 10;
    auto* target=mPlatoon->FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,
                                      PlatoonPosition(*mPlatoon),mSearchRadius);
    mTarget.Set(target);
    if (target) {
        auto* influence=mPlatoon->mArmy->GetInfluenceMap();
        if (!influence) throw std::logic_error("land scout requires an influence map");
        if (influence->ThreatAt(target->GetPosition(),1,true,THREATTYPE_AntiSurface,ALLIANCE_Enemy)<=0) {
            StopPlatoon(*mPlatoon,AllAssignedSquads);
            auto pos=target->GetPosition();
            AggressiveMovePlatoon(*mPlatoon,pos);
            return 30;
        }
    }
    return Scout(*mPlatoon,mDestination,false);
}
} // namespace Moho
