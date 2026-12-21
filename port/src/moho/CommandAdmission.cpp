#include "IssueCommand.h"
#include "AiTransport.h"
#include "CommandNavigation.h"
#include "CommandPath.h"
#include "CommandQueue.h"
#include "DrawMath.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"
#include "gpg/Str.h"
#include <climits>
extern "C" {
#include "lua.h"
}

namespace Moho {
namespace {
bool SuppressDuplicates(EUnitCommandType type) {                              // 0x7fef64
    switch (type) {
    case UNITCOMMAND_Move: case UNITCOMMAND_FormMove:
    case UNITCOMMAND_Attack: case UNITCOMMAND_FormAttack:
    case UNITCOMMAND_Patrol: case UNITCOMMAND_FormPatrol:
    case UNITCOMMAND_Reclaim: case UNITCOMMAND_Repair: case UNITCOMMAND_Capture:
    case UNITCOMMAND_TransportLoadUnits: case UNITCOMMAND_TransportReverseLoadUnits:
    case UNITCOMMAND_Upgrade: case UNITCOMMAND_Sacrifice:
    case UNITCOMMAND_AggressiveMove: case UNITCOMMAND_FormAggressiveMove: case UNITCOMMAND_Dock:
        return true;
    default: return false;
    }
}

bool SameParticipants(const CommandUnits& a,CommandUnits& b) {                 // 0x7fc080
    if (a.mMembers.size()!=b.mMembers.size()) return false;
    for (auto* entity:a.mMembers) {
        auto** it=b.LowerBound(entity->AsUnit());                             // 0x6adfd0
        if (it==b.mMembers.end() || *it!=entity) return false;
    }
    return true;
}
bool Duplicate(const SUnitCommand& order,const CUnitCommandQueue& q,CommandUnits& units) {
    auto* current=q.Front();
    if (!current || current->mVariable.mType!=order.mType || q.Second()) return false;
    auto& target=current->mVariable.mTarget;
    switch (order.mTarget.mType) {
    case STITARGET_Entity:
        if (target.mEntity.value!=order.mTarget.mEntity.value) return false;
        break;
    case STITARGET_Position: {
        auto d=order.mTarget.mPosition-target.mPosition;
        if (!(draw::Sqrt(d.Dot(d))<.001f)) return false;
        break;
    }
    default: return false;
    }
    return SameParticipants(current->mUnits,units);
}
bool WithinBounds(const Sim& sim,const SimArmy& army,const gpg::Vector3& pos) {
    if (!sim.mMap || !WithinMap(*sim.mMap,pos,0,army.Flag194())) return false;
    if (army.GetNoRushTicks()<=0) return true;
    auto& a=army.mVariable;
    float x=(a.mPoint164.x+a.mPoint174.x)-pos.x;
    float z=(a.mPoint164.y+a.mPoint174.y)-pos.z;
    return !(float(draw::Sqrt(z*z+x*x))>a.mUnknown170);
}

bool BuildingEscapePod(const Unit& unit) {
    return unit.HasCategory("ESCAPEPOD") && unit.HasState(UNITSTATE_Building);
}

int Truncate(float x) {
    return x>=-0x1p31f && x<0x1p31f?int(x):INT_MIN;
}

bool CanTravel(const SUnitCommand& order,const Unit& unit,bool clear) {
    const auto& destination=order.mTarget.mPosition;
    if (unit.HasState(UNITSTATE_Hunkered) || !HasCoordinates(destination) || !unit.mSim ||
        !PathAllowed(*unit.mSim,Truncate(destination.x),Truncate(destination.z),unit,254)) return false;
    auto* last=unit.mCommandQueue ? unit.mCommandQueue->Back() : nullptr;
    float bonus=0;
    if (unit.mNavigationAgent) {
        if (auto group=unit.mNavigationAgent->mGroup.lock()) bonus=2*group->mUnknown58;
    }
    auto& origin=!clear && last ? last->mVariable.mTarget.mPosition : unit.GetPosition();
    float x=destination.x-origin.x,z=destination.z-origin.z;
    float distance=float(draw::Sqrt(z*z+x*x));
    auto index=order.mType==UNITCOMMAND_Jump?27:28;                            // +0x9c,+0xa0
    return !(distance>double(unit.GetAttributes().mValues[index])+bonus);
}

bool CanAttack(Unit& unit,Entity* target) {
    if (!unit.HasUnitMotion() && !unit.mAttacker) return false;
    if (!target) return true;
    auto* other=target->AsUnit();
    if (other && other->GetUnitBlueprint() && other->GetUnitBlueprint()->mGeneral.mEnvironmental) return true;
    if (target->AsProp()) return false;
    if (!target->mArmy || !unit.mArmy || !unit.mArmy->IsAlly(target->mArmy->mConstant.mIndex)) return true;
    auto* bp=unit.GetUnitBlueprint();
    return bp && bp->mAI.mAttacker.mIgnoreAlliances;
}

bool SameId(const std::string& a,const std::string& b) {
    return gpg::STR_ToLower(a.c_str())==gpg::STR_ToLower(b.c_str());
}
bool CanUpgrade(Unit& unit,const RUnitBlueprint* next) {
    auto* bp=unit.GetUnitBlueprint();
    if (!bp || !next) return false;
    const auto& seed=next->mGeneral.mSeedUnit.mName;
    const auto& to=bp->mGeneral.mUpgradesTo.mName;
    const auto& base=next->mGeneral.mUpgradesFromBase.mName;
    if (!seed.empty()) {
        if (!SameId(bp->mBlueprintId,seed)) return false;
    } else if (to.empty()) return false;
    else if (SameId(base,"none")) {
        if (!SameId(to,next->mBlueprintId) && !SameId(to,next->mGeneral.mUpgradesFrom.mName))
            return false;
    } else if (!SameId(bp->mBlueprintId,base) && !SameId(bp->mGeneral.mUpgradesFromBase.mName,base))
        return false;

    // Mark the unit even when the final queue comparison rejects this upgrade.
    unit.mVariable.mUnknown116=true;
    auto* last=unit.mCommandQueue ? unit.mCommandQueue->Back() : nullptr;
    return !last || last->mVariable.mType!=UNITCOMMAND_Upgrade || !last->mConstant.mBlueprint ||
           !SameId(last->mConstant.mBlueprint->mBlueprintId,next->mBlueprintId);
}

bool CanBuild(Unit& unit,EUnitCommandType type) {
    if (!unit.HasCategory("FACTORY") && !unit.HasCategory("ENGINEER") &&
        !unit.HasCategory("NEEDMOBILEBUILD") && !unit.HasCategory("POD")) return false;
    auto* bp=unit.GetUnitBlueprint();
    auto* queue=unit.mCommandQueue;
    if (!bp || !queue) return false;
    auto& build=bp->mBuild;
    if (build.mBuildSingle) {
        if (queue->mCommands.empty()) return true;
        auto* front=queue->Front();
        if (!front || front->mVariable.mType==UNITCOMMAND_BuildMobile ||
            front->mVariable.mType==UNITCOMMAND_BuildFactory) return false;
    }
    if (build.mBuildClearsCommandQueue) {
        queue->mType=type;
        queue->Clear();
    }
    return true;
}

Unit* Source(Entity& target) {
    if (auto* blip=target.AsBlip()) return blip->mSource.Get();
    return target.AsUnit();
}

bool CanCapture(Unit& unit,Entity* target) {
    if (unit.mUnit77C.Get() && !unit.HasCategory("POD")) return false;
    if (!unit.HasCategory("CAPTURE")) return false;
    if (!target) return true;
    auto* other=Source(*target);
    return other && other->GetAttributes().mUnknownB5 && other->mArmy &&
           other->mArmy->AllianceTo(unit.mArmy)!=ALLIANCE_Ally &&
           !other->IsDead() && !other->IsBeingBuilt();
}

bool CanRepairOrReclaim(EUnitCommandType type,Unit& unit,Entity* target) {
    if (type==UNITCOMMAND_Repair && !target) return false;
    if (unit.mUnit77C.Get() && !unit.HasCategory("POD")) return false;
    if (type==UNITCOMMAND_Reclaim) {
        if (!target || target->IsBeingBuilt()) return true;
        if (!target->mConstant.mBlueprint || !target->HasCategory("RECLAIMABLE") ||
            target->mVariable.mLayer==LAYER_Air) return false;
        auto* other=Source(*target);
        return !other || other->GetAttributes().mUnknownB4;
    }
    if (!unit.mArmy || unit.mArmy->AllianceTo(target->mArmy)==ALLIANCE_Enemy) return false;
    auto* other=target->AsUnit();
    return !other || (other!=&unit && other->GetAttributes().mUnknownB6);
}

bool CanGuard(Unit& unit,Entity* target) {
    auto* attached=unit.mUnit77C.Get();
    if (attached && !attached->HasCategory("CARRIER") && !unit.HasCategory("POD")) return false;
    if (BuildingEscapePod(unit)) return false;
    auto* other=target?target->AsUnit():nullptr;
    if (!other) return unit.HasUnitMotion();
    if (other==&unit) return false;
    if (!other->HasUnitMotion() && !unit.HasUnitMotion() &&
        other->HasCategory("FACTORY") && unit.HasCategory("FACTORY")) {
        auto* first=other->GetUnitBlueprint();
        auto* second=unit.GetUnitBlueprint();
        if (!first || !second || (first->mEconomy.mBuildable*second->mEconomy.mBuildable).empty())
            return false;
    }
    if (other->HasCategory("FERRYBEACON") && unit.FirstCommandUnit()==other) return false;
    if (!unit.HasUnitMotion() && !unit.HasCategory("CARRIER") && unit.mSim && unit.mSim->mRules) {
        const auto& factory=unit.mSim->mRules->LookupCategory("FACTORY").mSet;
        auto* bp=unit.GetUnitBlueprint();
        auto* dest=other->GetUnitBlueprint();
        if (bp && factory.Contains(unsigned(bp->mBlueprintOrdinal)) &&
            (!dest || !factory.Contains(unsigned(dest->mBlueprintOrdinal)))) return false;
    }
    if (other->GuardTarget()==&unit) other->SetGuardTarget(nullptr);
    return true;
}

bool BlocksTeleport(Unit& unit,Entity& target) {
    if (!target.HasCategory("TELEPORTATIONTERMINUS") && !target.HasCategory("TELEPORTATION"))
        return false;
    auto* bp=unit.GetUnitBlueprint();
    return bp && bp->mAir.mCanFly;
}

bool CanLoad(Unit& unit,Entity* target) {
    if (unit.mUnit77C.Get() || unit.HasCategory("PODS")) return false;
    if (!target) return true;
    auto* other=target->AsUnit();
    if (!other) return !BlocksTeleport(unit,*target);
    if (other!=&unit && !(unit.GetAttributes().mCommandCaps&RULEUCC_CallTransport)) return false;
    if (other->mVariable.mLayer==LAYER_Seabed) return false;
    if ((other->HasCategory("FERRYBEACON") && !other->HasCategory("TELEPORTATIONTERMINUS")) ||
        (other->HasCategory("FACTORY") && !other->HasCategory("AIRSTAGINGPLATFORM") &&
         !other->HasCategory("TELEPORTATION"))) {
        if (other->HasCategory("FERRYBEACON") && unit.FirstCommandUnit()==other) return false;
        return unit.HasUnitMotion() && !unit.HasCategory("TRANSPORTATION");
    }
    if (other->IsDead() || other->IsBeingBuilt() || !other->mTransport ||
        BlocksTeleport(unit,*target)) return false;
    if (other==&unit || other->mTransport->CanLoadUnit(&unit)) return true;
    CallEntityMethod(*other,"OnTransportReject");
    return false;
}

bool CanReverseLoad(Unit& unit,Entity* target,const CommandUnits& units) {
    if (!unit.HasUnitMotion() && !unit.HasCategory("AIRSTAGINGPLATFORM")) return false;
    if (unit.mUnit77C.Get() || unit.HasCategory("PODS")) return false;
    Unit* last=nullptr;
    for (auto* member:units.mMembers) {
        auto* other=member?member->AsUnit():nullptr;
        if (!other || other->IsDead() || other->IsBeingBuilt() || !other->mTransport) continue;
        last=other;
        auto* cargo=target?target->AsUnit():nullptr;
        if (!cargo) break;
        if (other->mTransport->CanLoadUnit(cargo)) return other->mVariable.mLayer!=LAYER_Seabed;
    }
    if (last && last!=&unit) CallEntityMethod(*last,"OnTransportReject");
    return false;
}

} // namespace

// 0x6abd50, 0x6ada60. The callback receives self and the unit's table.
// Keep its weak link until both Lua references and the stack are restored.
static bool CheckUnitCallback(Unit& unit,const char* method) {
    ScopedWeakPtr<Entity> alive(&unit);
    auto callback=unit.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return false;
    int top=lua_gettop(L);
    bool allowed=callback.Push() && lua_toboolean(L,-1) && unit.Table().Push() &&
                 unit.Table().Push() && lua_pcall(L,2,1,0)==0 && lua_toboolean(L,-1);
    lua_settop(L,top);
    return allowed;
}

bool CheckCanBeKilled(Unit& unit) { return CheckUnitCallback(unit,"CheckCanBeKilled"); }
bool CheckCanTakeDamage(Unit& unit) { return CheckUnitCallback(unit,"CheckCanTakeDamage"); }

bool UNIT_CanIssueCommand(const SUnitCommand& order,Unit& unit,bool clear,CommandUnits units) {
    auto* next=order.mBlueprint?order.mBlueprint->AsUnit():nullptr;
    auto* sim=unit.mSim;
    auto* army=unit.mArmy;
    auto* target=sim && sim->mEntities ? sim->mEntities->Find(order.mTarget.mEntity) : nullptr;
    if (unit.IsDead() || (unit.IsBeingBuilt() && !unit.HasCategory("FACTORY"))) return false;
    if (!HasCommandCapability(unit.GetAttributes().mCommandCaps,order.mType)) return false;
    if (unit.mCommandQueue && SuppressDuplicates(order.mType) && clear &&
        Duplicate(order,*unit.mCommandQueue,units)) return false;
    if (order.mTarget.mType!=STITARGET_None) {
        auto& p=target ? target->mVariable.mTransform28.position : order.mTarget.mPosition;
        if (!sim || !army || !WithinBounds(*sim,*army,p)) return false;
    }
    switch (order.mType) {
    case UNITCOMMAND_Move: case UNITCOMMAND_FormMove:
    case UNITCOMMAND_Patrol: case UNITCOMMAND_FormPatrol:
    case UNITCOMMAND_AggressiveMove: case UNITCOMMAND_FormAggressiveMove: {
        auto* attached=unit.mUnit77C.Get();
        return (!attached || unit.HasCategory("POD") || attached->HasCategory("CARRIER")) &&
               unit.HasUnitMotion() && HasCoordinates(order.mTarget.mPosition) &&
               order.mTarget.mType!=STITARGET_None && !BuildingEscapePod(unit);
    }
    case UNITCOMMAND_Jump:
    case UNITCOMMAND_Teleport: return CanTravel(order,unit,clear);
    case UNITCOMMAND_Attack:
    case UNITCOMMAND_FormAttack: return CanAttack(unit,target);
    case UNITCOMMAND_Upgrade: return CanUpgrade(unit,next);
    case UNITCOMMAND_Dive: return unit.mUnitVariable.mMovement==RULEUMT_SurfacingSub;
    case UNITCOMMAND_BuildFactory:
    case UNITCOMMAND_BuildMobile: return CanBuild(unit,order.mType);
    case UNITCOMMAND_Capture: return CanCapture(unit,target);
    case UNITCOMMAND_Repair:
    case UNITCOMMAND_Reclaim: return CanRepairOrReclaim(order.mType,unit,target);
    case UNITCOMMAND_Guard: return CanGuard(unit,target);
    case UNITCOMMAND_TransportLoadUnits: return CanLoad(unit,target);
    case UNITCOMMAND_TransportReverseLoadUnits: return CanReverseLoad(unit,target,units);
    case UNITCOMMAND_Dock:
        return (unit.GetAttributes().mCommandCaps&RULEUCC_Dock) && target &&
               (target->HasCategory("PODSTAGINGPLATFORM") || unit.HasCategory("POD"));
    case UNITCOMMAND_Ferry:
        return !unit.mUnit77C.Get() && unit.HasCategory("TRANSPORTATION") && unit.mTransport;
    case UNITCOMMAND_TransportUnloadUnits:
    case UNITCOMMAND_TransportUnloadSpecificUnits:
        return unit.mVariable.mLayer!=LAYER_Seabed && (unit.mTransport || unit.mUnit77C.Get());
    case UNITCOMMAND_KillSelf: return !unit.IsBeingBuilt() && CheckCanBeKilled(unit);
    case UNITCOMMAND_Escort: {
        if (!(unit.GetAttributes().mCommandCaps&RULEUCC_Escort)) return false;
        auto* other=target?target->AsUnit():nullptr;
        if (!other) return unit.HasUnitMotion();
        if (other==&unit) return false;
        if (other->EscortTarget()==&unit) other->SetEscortTarget(nullptr);
        return true;
    }
    case UNITCOMMAND_Stop: return !BuildingEscapePod(unit);
    default: return true;
    }
}
} // namespace Moho
