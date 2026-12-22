#include "AiBrainLuaInternal.h"
#include "AiBrainSkirmishState.h"
#include "AiConstructionUtility.h"
#include "AiMarker.h"
#include "AiReconDB.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiStrategyVector.h"
#include "AiSkirmishStrategicTask.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "LuaFactory.h"
#include "SkirmishBlueprint.h"
#include "STIMap.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstring>

namespace Moho {
AiSkirmishStrategicManager::AiSkirmishStrategicManager(                       // 0x95f750
    CAiBrain& brain,RAiSkirmishArchetypeBlueprint& plan)
    : AiSkirmishSpending(brain),CScriptObject(SkirmishBaseMethods().Get(brain.mSim->mLua)),
      AiSkirmishStrategicTask(*this),mArchetype(&plan),mEvents(std::make_unique<AiSkirmishEventManager>()) {
    Sim& sim=*brain.mSim;
    if (!sim.mSkirmish) {
        auto* owner=brain.mSkirmish->mGlobalOwner;
        auto* recon=brain.mArmy->GetRecon();
        if (!owner || !recon) throw LuaRuntimeError("missing skirmish utility owner or reconnaissance");
        *owner=AiSkirmishGlobalUtility::Create(sim);
        sim.mSkirmish=owner->get();
        if (!recon->FogOfWar()) sim.mSkirmish->DisableFogOfWar();
    }
    sim.mSkirmish->Activate();
    brain.mTaskStages[4]->NewThread(this,false);
    sim.mConstruction->Initialize();
    mEvents->Start(brain);
    mResources->Initialize(sim);
    ApplyPlan(plan);
    GiveRemainder();
    LoadMarkers(*sim.mGraphs,*sim.mMap);
    AddResponses(*sim.mRules);
    SelectTeam(*brain.mArmy,sim);
    if (!sim.mArmies.empty() && sim.mArmies.front()) {
        auto* first=sim.mArmies.front()->GetBrain();
        if (first && first->mSkirmish->mNetworks.empty()) first->LoadNetData();
    }
}

void AiSkirmishStrategicManager::LoadMarkers(const AiMarkerUtility& graphs,const STIMap& terrain) {
    for (const auto& marker:graphs.Markers(MARKERTYPE_DefensivePoint)) {   // 0x966570
        mOwnedPoints.push_back(std::make_unique<AiSkirmishDefensivePoint>(marker.mPosition));
        strategy_vector::Append(mDefensivePoints,mOwnedPoints.back().get());
    }
    auto markers=graphs.Markers(MARKERTYPE_BaseMarker);
    for (auto type:{MARKERTYPE_ExpansionArea,MARKERTYPE_MassMarker,MARKERTYPE_ExpansionMarker,
                    MARKERTYPE_DefensivePoint,MARKERTYPE_NavalArea,MARKERTYPE_PathNode})
        graphs.Append(type,markers);
    for (const auto& marker:markers) {
        const auto& p=marker.mPosition;
        // 0x95fec0 pushes the first two floats, retaining the third as Z.
        AiSkirmishIntelData point;
        point.mPosition={p.x,terrain.SurfaceHeight(p.x,p.y),p.z};
        strategy_vector::Append(mScoutPoints,point);
    }
}

void AiSkirmishStrategicManager::AddResponses(const RRuleGameRules& rules) {
    auto* catalog=rules.SkirmishResponses();
    if (!catalog) throw LuaRuntimeError("missing skirmish response catalog");
    const auto entries=*catalog;
    for (const auto& [id,response]:entries) {
        if (!response) throw LuaRuntimeError("missing skirmish response blueprint");
        const auto& names=response->mResponseGroups;
        for (const auto& group:mArchetype->mArchetypeResponseGroups) {
            if (std::any_of(names.begin(),names.end(),[&](const auto& n) {
                    return !std::strcmp(n.c_str(),group.c_str());
                })) {
                mEvents->Add(*response);
                break;
            }
        }
    }
}

void AiSkirmishStrategicManager::SelectTeam(SimArmy& army,Sim& sim) {
    for (unsigned i=0;i<sim.mArmies.size();++i) {
        auto* member=sim.mArmies[i];
        if (!member) continue;
        auto relation=army.AllianceTo(member);
        if (relation==ALLIANCE_Enemy) {
            auto* map=army.GetInfluenceMap();
            if (!map) throw LuaRuntimeError("missing skirmish influence map");
            const auto& p=member->mVariable.mPoint164;
            auto& cell=map->mCells.at(map->Index({p.x,0,p.y}));
            auto& value=cell.mAssigned.at(i).mValues[9];
            value=std::int16_t(value+1);
            cell.mDecay.at(i).mValues[9]=float(value)*0.f;
        } else if (relation==ALLIANCE_Ally) {
            auto* brain=member->GetBrain();
            auto* peer=brain ? brain->GetStrategicManager():nullptr;
            if (!peer || !peer->mTeam) continue;
            mTeamOwner=peer->mTeamOwner;
            mTeam=peer->mTeam;
            // Later enemies are skipped as soon as an existing team wins.
            return;
        }
    }
    mTeamOwner=std::make_shared<AiSkirmishTeamManager>();
    mTeamOwner->Initialize(army);
    mTeam=mTeamOwner.get();
}

gpg::Vector3 AiSkirmishStrategicManager::NearestOccupiedDefense(const gpg::Vector3& origin) const {
    gpg::Vector3 selected{};
    float nearest=-1.f;
    for (const auto* point:mDefensivePoints) {
        if (!point->mOccupied) continue;
        float x=origin.x-point->mPosition.x,z=origin.z-point->mPosition.z;
        float distance=z*z+x*x;
        if (nearest<0.f || nearest>distance) {
            selected=point->mPosition;
            nearest=distance;
        }
    }
    return selected;
}

void CAiBrain::CreateStrategicManager(RAiSkirmishArchetypeBlueprint& plan) {    // 0x6304a0
    if (!mSim || !mSim->mLua || !mArmy || !mTaskStages[4] || !mSim->mConstruction ||
        !mSim->mGraphs || !mSim->mRules || !mSim->mMap)
        throw LuaRuntimeError("incomplete strategic AI simulation");
    StartPositionQuery();
    auto manager=std::make_unique<AiSkirmishStrategicManager>(*this,plan);
    mCommandSpending=manager.get();
    mSkirmish->mStrategic=std::move(manager);
}

namespace ai_lua {
namespace {
int CreateStrategicManager(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {       // 0x648010
    std::string name=String(L,2);
    gpg::LOG_Printf("*AI DEBUG: Starting StrategicManager with blueprint - %s",name.c_str());
    auto* rules=brain.mSim ? brain.mSim->mRules:nullptr;
    auto* plan=rules ? rules->FindSkirmishArchetype(RResId(name.c_str())):nullptr;
    if (!plan) throw LuaRuntimeError("missing skirmish archetype blueprint");
    brain.CreateStrategicManager(*plan);
    return 0;
}
} // namespace
const LuaBinding strategyCreate[]{
    {"CreateStrategicManager","CAiBrain:CreateStrategicManager(archetype)",Method<CreateStrategicManager>}
};
} // namespace ai_lua
} // namespace Moho
