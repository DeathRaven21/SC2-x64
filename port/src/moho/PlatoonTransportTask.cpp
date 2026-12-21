#include "PlatoonTransportTask.h"
#include "AiAttacker.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiTransport.h"
#include "CommandQueue.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "IssueCommand.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "PlatoonCargo.h"
#include "PlatoonCarriers.h"
#include "PlatoonTeleport.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <algorithm>
#include <climits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

int Cell(float x) { return x>=-0x1p31f && x<0x1p31f?int(x):INT_MIN; }

CUnitCommand* Order(Sim& sim,const UnitSet& units,EUnitCommandType type,Vec point,bool clear=false) {
    SUnitCommand order(type);
    order.mTarget={STITARGET_Position,{0xf0000000u},point};
    return UNIT_IssueCommand(sim,order,units,clear,UNIT_CanIssueCommand);
}

std::vector<Vec> FlightPath(const CPlatoon& platoon,Vec goal) {
    std::vector<Vec> path;
    auto* graphs=platoon.mSim->mGraphs;
    if (!graphs || !graphs->HasGraph("AirGraph")) return path;
    auto first=graphs->NearestNodeToward("AirGraph",PlatoonPosition(platoon),goal);
    auto last=graphs->NearestNodeToward("AirGraph",goal,PlatoonPosition(platoon));
    float distance=0;
    // The x86 routine sets the graph weight to 20 for just this query.
    graphs->FindPath("AirGraph",path,distance,first,last,platoon.mArmy->GetInfluenceMap(),THREATTYPE_AntiAir,20.f);
    if (!path.empty()) path.push_back(goal);
    return path;
}
} // namespace

float TransportSurface(const STIMap& map,int x,int z) {
    float sample=map.TerrainSample(x,z);
    return map.HasWater() && map.WaterElevation()>sample?map.WaterElevation():sample;
}

UnitSet PlatoonScoutUnits(const CPlatoon& platoon) {
    auto* squad=platoon.GetSquad(SQUADCLASS_Scout);
    return squad?squad->Units():UnitSet{};
}

PlatoonTransportTask::PlatoonTransportTask(PlatoonTask& parent,Vec goal,Vec base)
    : PlatoonTask(&parent),mGoal(goal),mBase(base),mTimeout(15.f) {
    mSaved12F=mPlatoon->mFlag12F;                                             // 0x903300
    mPlatoon->mFlag12F=false;
    mPickup=PlatoonPosition(*mPlatoon);
    if (mSim->mEntities) mPassengers.Link().MoveToTailOf(&mSim->mEntities->mEntitySets);
    mPlatoon->mFlag132=true;
    mPassengers=mPlatoon->Units();
}

PlatoonTransportTask::~PlatoonTransportTask() {
    if (mPlatoon) mPlatoon->mFlag12F=mSaved12F;
}

void PlatoonTransportTask::Append(const CUnitCommandList& orders) {
    for (const auto& weak:orders) InsertWeak(mCommands,mCommands.size(),1,weak);
}

int PlatoonTransportTask::Acquire() {
    if (mTimeout>0 && mElapsed>mTimeout) return kTaskDone;
    UnitSet carriers;
    if (!SelectCarriers(*mPlatoon,carriers)) {
        mElapsed+=5;
        return 50;
    }
    mPlatoon->Assign(carriers,SQUADCLASS_Scout);
    ++mPhase;
    mElapsed=0;
    return 1;
}

int PlatoonTransportTask::Rendezvous() {
    if (!mApproaching) {
        StopPlatoon(*mPlatoon,SQUADCLASS_Scout);
        Append(MovePlatoon(*mPlatoon,mPickup,false,false,SQUADCLASS_Scout,true));
        mApproaching=true;
        return 30;
    }
    PruneCommands();
    if (!mCommands.empty()) return 30;
    if (!HasCarrierCapacity(*mPlatoon)) {
        ReturnPlatoonTransports(*mPlatoon,mBase);
        --mPhase;
        mApproaching=false;
        return 10;
    }
    ++mPhase;
    return kTaskAgain;
}

bool PlatoonTransportTask::SendBackUnloadedUnits() {
    auto selection=mPlatoon->Units();
    auto passengers=mSim->mRules->ParseCategory("ALLUNITS -TRANSPORTATION");
    UnitSet waiting;
    bool loaded=false;
    for (auto* entity:selection.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!passengers.mSet.Contains(unsigned(unit->GetUnitBlueprint()->mBlueprintOrdinal))) continue;
        if (unit->HasState(14)) loaded=true;
        else waiting.Insert(unit);
    }
    if (!waiting.mMembers.empty()) {
        for (auto* entity:waiting.mMembers) {
            auto* unit=static_cast<Unit*>(entity);
            if (unit->mCommandQueue) unit->mCommandQueue->Clear();
            if (unit->mAttacker) unit->mAttacker->ClearTarget();
        }
        Vec goal{};
        if (auto* base=mPlatoon->mSkirmishBase) goal=base->mPosition;
        else {
            // The army fallback supplies X and Z but leaves Y uninitialized.
            auto point=mPlatoon->mArmy->GetStartPosition();
            goal={point.x,0,point.y};
        }
        Order(*mSim,waiting,UNITCOMMAND_Move,goal,true);
        mPlatoon->mArmy->AssignToPlatoon(waiting,"ArmyPool");
    }
    return loaded;
}

int PlatoonTransportTask::Load() {
    if (!mLoading) {
        StopPlatoon(*mPlatoon,AllAssignedSquads);
        Append(LoadPlatoonTransports(*mPlatoon,mSim->mRules->LookupCategory("ALLUNITS")));
        mElapsed+=3;
        mLoading=true;
        return 30;
    }
    PruneCommands();
    if (mElapsed<=32 && !mCommands.empty()) {
        mElapsed+=3;
        return 30;
    }
    if (mElapsed>32 && !mCommands.empty() && !SendBackUnloadedUnits()) {
        gpg::LOG_Printf("*AI DEBUG: platoon not properly emptied in platoon transport task");
        if (mParentResult) *mParentResult=EPlatoonResult(2);
        return kTaskDone;
    }
    mElapsed=0;
    ++mPhase;
    return kTaskAgain;
}

int PlatoonTransportTask::Depart() {
    if (mFlying) {
        mPhase=4;
        return kTaskAgain;
    }
    auto path=FlightPath(*mPlatoon,mGoal);
    auto carriers=PlatoonScoutUnits(*mPlatoon);
    // The task keeps a slot even if a command fails admission. The next
    // poll removes the null weak pointers together with completed orders.
    auto issue=[&](EUnitCommandType type,Vec point) {
        mCommands.emplace_back(Order(*mSim,carriers,type,point));
    };
    if (path.empty()) issue(UNITCOMMAND_TransportUnloadUnits,mGoal);
    for (std::size_t i=0;i<path.size();++i) {
        auto target=path[i];
        if (i+1==path.size()) {
            auto cell=TruncatedCell(target);
            if (!PathAllowed(*mSim,Cell(target.x),Cell(target.z),PlatoonPathMove(*mPlatoon),254)) {
                if (!AdjustPathCell(*mSim,PlatoonPathMove(*mPlatoon),cell,253,20)) continue;
                target={float(cell.x),TransportSurface(*mSim->mMap,cell.x,cell.z),float(cell.z)};
            }
            issue(UNITCOMMAND_Move,target);
            issue(UNITCOMMAND_TransportUnloadUnits,target);
        } else issue(UNITCOMMAND_Move,target);
    }
    mFlying=true;
    return 50;
}

int PlatoonTransportTask::Arrive() {
    PruneCommands();
    if (!mCommands.empty()) return 20;
    auto carriers=PlatoonScoutUnits(*mPlatoon);
    for (auto* member:carriers.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit->mTransport && !unit->mTransport->Stored().mMembers.empty()) {
            --mPhase;
            mFlying=false;
            return kTaskAgain;
        }
    }
    ReturnPlatoonTransports(*mPlatoon,mBase);
    return kTaskDone;
}

int PlatoonTransportTask::Execute() {
    auto alive=[](Entity* p) { return p && !static_cast<Unit*>(p)->IsDead(); };
    if (mPhase!=5 && std::none_of(mPassengers.mMembers.begin(),mPassengers.mMembers.end(),alive)) {
        ReturnPlatoonTransports(*mPlatoon,mBase);
        if (mParentResult) *mParentResult=EPlatoonResult(2);
        return kTaskDone;
    }
    switch (mPhase) {
    case 0: return Acquire();
    case 1: return Rendezvous();
    case 2: return Load();
    case 3: return Depart();
    case 4: return Arrive();
    default: return 1;
    }
}
} // namespace Moho
