#include "PlatoonNeuralRetreat.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "GameSort.h"
#include "InfluenceMap.h"
#include "PlatoonNeuralOrders.h"
#include "PlatoonOrders.h"
#include "PlatoonSurfaceOrders.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "STIMap.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"

namespace Moho {
namespace {
float DistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
} // namespace

bool NeuralDefenseOrder::operator()(const Unit* a,const Unit* b) const {
    return DistanceSquared(a->GetPosition(),position)<DistanceSquared(b->GetPosition(),position);
}

bool NearestSafeBase(const AiSkirmishStrategicManager& strategy,const gpg::Vector3& p,
                     gpg::Vector3& out) {
    float best=-1.f;
    for (const auto& [name,base]:strategy.mBases) {
        if (!base || !base->mState->mActive) continue;
        if (name!="INITIAL") {
            auto* map=strategy.mBrain->mArmy->GetInfluenceMap();
            if (!map || map->ThreatAt(base->mPosition,1,false,THREATTYPE_Overall,-1)>0) continue;
        }
        float d=DistanceSquared(p,base->mPosition);
        if (best<0 || d<=best) {
            out=base->mPosition;
            best=d;
        }
    }
    return best>=0;
}

namespace {
void MoveToFriendlyDefense(CPlatoon& platoon,const gpg::Vector3& position,bool stopFirst) {
    auto category=platoon.mSim->mRules->ParseCategory("DEFENSE");
    auto nearby=platoon.mArmy->GetBrain()->GetUnitsAroundPoint(category,position,225.f,ALLIANCE_Ally);
    if (nearby.mMembers.empty()) return;
    std::vector<Unit*> units;
    for (auto* e:nearby.mMembers) units.push_back(static_cast<Unit*>(e));
    GameSort(units.begin(),units.end(),int(units.size()),NeuralDefenseOrder{position});
    if (stopFirst) StopPlatoon(platoon,AllAssignedSquads);
    auto goal=units.front()->GetPosition();
    MovePlatoon(platoon,goal,true,false,AllAssignedSquads,true);
}

// Air and land consider the closer of an occupied defense and a safe
// base. Equal distance chooses the base and its larger holding radius.
bool MoveToCover(AiSkirmishStrategicManager& strategy,CPlatoon& platoon,
                 const gpg::Vector3& position) {
    auto defense=strategy.NearestOccupiedDefense(position);
    gpg::Vector3 home{};
    NearestSafeBase(strategy,position,home);
    float d=DistanceSquared(position,defense);
    float b=DistanceSquared(position,home);
    if (!(b>d ? d>1600.f:b>6400.f)) return false;
    MovePlatoon(platoon,b>d?defense:home,true,false,AllAssignedSquads,true);
    return true;
}
} // namespace

void NeuralAirRetreat(NeuralAirOrders& orders,CPlatoon& platoon,
                      const gpg::Vector3& position,bool& attacked) {
    if (!orders.Acquire(platoon,NeuralAirAction::LowestHealth)) return;
    SIM_Log(*platoon.mSim,"Army %i: NeuralAirAttack: MoveToNearestBase\n",int(platoon.mArmy->mConstant.mIndex));
    if (!orders.mStrategy) {
        MoveToFriendlyDefense(platoon,position,true);
    } else if (!MoveToCover(*orders.mStrategy,platoon,position)) {
        orders.Issue(platoon,NeuralAirAction::LowestHealth);
        attacked=true;
    }
}

void NeuralSurfaceRetreat(NeuralSurfaceOrders& orders,CPlatoon& platoon,
                          const gpg::Vector3& position,bool& attacked,bool& landFlag74) {
    auto& sim=*platoon.mSim;
    auto index=int(platoon.mArmy->mConstant.mIndex);
    auto* strategy=orders.mStrategy;
    if (orders.mNaval) {
        SIM_Log(sim,"Army %i: NeuralNavalAttack: MoveToNearestBase",index);
        if (!strategy) {
            MoveToFriendlyDefense(platoon,position,true);
            return;
        }
        gpg::Vector3 home{};
        NearestSafeBase(*strategy,position,home);
        auto cell=TruncatedCell(home);
        if (!AdjustPathCell(sim,PlatoonPathMove(platoon),cell,0xfe,20) || !sim.mMap) return;
        home={float(cell.x),sim.mMap->TerrainSample(cell.x,cell.z),float(cell.z)};
        if (DistanceSquared(position,home)>6400.f) {
            MovePlatoon(platoon,home,true,false,AllAssignedSquads,true);
            return;
        }
    } else {
        orders.Acquire(platoon,NeuralSurfaceAction::LowestHealth);
        if (!orders.mTarget.Get()) return;
        landFlag74=false;
        SIM_Log(sim,"Army %i: NeuralLandAttack: MoveToNearestBase",index);
        if (!strategy) {
            MoveToFriendlyDefense(platoon,position,false);
            return;
        }
        if (MoveToCover(*strategy,platoon,position)) return;
    }
    orders.Issue(platoon,NeuralSurfaceAction::LowestHealth);
    attacked=true;
}
} // namespace Moho
