#include "PlatoonOrders.h"
#include "AiAttacker.h"
#include "DrawMath.h"
#include "EntityAttach.h"
#include "IssueCommand.h"
#include "MathReflect.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "PlatoonNavigation.h"
#include "PlatoonTeleport.h"
#include "RandomStream.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
Sim& SurfaceGoal(CPlatoon& platoon,gpg::Vector3& goal) {
    if (!platoon.mSim || !platoon.mSim->mMap) throw std::logic_error("missing platoon movement terrain");
    auto& sim=*platoon.mSim;
    goal.y=sim.mMap->SurfaceHeight(goal.x,goal.z);
    return sim;
}

UnitSet WithTransports(CPlatoon& platoon,ESquadClass kind) {
    UnitSet selected,transports;
    for (int k=1;k<6;++k) {
        auto* squad=platoon.GetSquad(ESquadClass(k));
        if (!squad) continue;
        auto members=squad->Units();
        for (auto* entity:members.mMembers) {
            auto* unit=static_cast<Unit*>(entity);
            if (unit && !unit->IsDead() && unit->HasCategory("TRANSPORTATION"))
                transports.Insert(unit);
        }
        if (kind==AllAssignedSquads || k==kind)
            for (auto* entity:members.mMembers) selected.Insert(static_cast<Unit*>(entity));
    }
    if (!selected.mMembers.empty()) {
        for (auto* entity:transports.mMembers) selected.Insert(static_cast<Unit*>(entity));
    }
    return selected;
}

CUnitCommandList Guard(CPlatoon& platoon,const SSTITarget& target,ESquadClass kind) {
    CUnitCommandList commands;
    auto issue=[&](const UnitSet& members) {
        SUnitCommand order(UNITCOMMAND_Guard);
        order.mTarget=target;
        if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,false,UNIT_CanIssueCommand))
            commands.emplace_back(c);
    };
    if (!platoon.mTextBC.empty()) issue(platoon.Units());
    else for (auto k:{SQUADCLASS_Attack,SQUADCLASS_Artillery}) {
        if (kind!=AllAssignedSquads && kind!=k) continue;
        if (auto* squad=platoon.GetSquad(k)) issue(squad->Units());
    }
    return commands;
}

CUnitCommandList Travel(CPlatoon& platoon,const gpg::Vector3& goal,ESquadClass kind,EUnitCommandType type) {
    CUnitCommandList commands;
    for (int k=SQUADCLASS_Attack;k<=SQUADCLASS_Scout;++k) {
        if (kind!=AllAssignedSquads && kind!=k) continue;
        if (auto* squad=platoon.GetSquad(ESquadClass(k))) {
            auto members=squad->Units();
            SUnitCommand order(type);
            order.mTarget={STITARGET_Position,{0xf0000000u},goal};
            if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,false,UNIT_CanIssueCommand))
                commands.emplace_back(c);
        }
    }
    return commands;
}
} // namespace

CUnitCommandList MovePlatoon(CPlatoon& platoon,gpg::Vector3& goal,bool clear,bool includeTransports,
                             ESquadClass kind,bool formation) {
    auto& sim=SurfaceGoal(platoon,goal);
    CUnitCommandList commands;
    auto issue=[&](const UnitSet& selection,bool group,int id) {
        SUnitCommand order(group ? UNITCOMMAND_FormMove:UNITCOMMAND_Move);
        order.mTarget={STITARGET_Position,{0xf0000000u},goal};
        if (group) order.SetFormation(id,ZeroQuaternionf(),1.f);
        if (auto* command=UNIT_IssueCommand(sim,order,selection,clear,UNIT_CanIssueCommand))
            commands.emplace_back(command);
    };
    if (includeTransports) {
        auto selected=WithTransports(platoon,kind);
        if (!selected.mMembers.empty()) issue(selected,false,-1);
    } else if (!platoon.mTextBC.empty()) {
        auto members=platoon.Units();
        issue(members,formation && members.mMembers.size()>1,0);
    } else {
        for (int k=1;k<6;++k) {
            if (kind!=AllAssignedSquads && k!=kind) continue;
            if (auto* squad=platoon.GetSquad(ESquadClass(k))) issue(squad->Units(),true,-1);
        }
    }
    return commands;
}

CUnitCommandList MovePlatoonToTarget(CPlatoon& platoon,Entity& target,bool includeTransports,
                                     ESquadClass kind) {
    CUnitCommandList commands;
    auto issue=[&](const UnitSet& members,bool formation) {
        SUnitCommand order(formation ? UNITCOMMAND_FormMove:UNITCOMMAND_Move);
        order.mTarget={STITARGET_Entity,target.mConstant.mEntity,{}};
        if (formation) order.SetFormation(0,ZeroQuaternionf(),1.f);
        if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,false,UNIT_CanIssueCommand))
            commands.emplace_back(c);
    };
    if (includeTransports) {
        auto selected=WithTransports(platoon,kind);
        if (!selected.mMembers.empty()) issue(selected,false);
    } else if (!platoon.mTextBC.empty()) {
        auto members=platoon.Units();
        issue(members,members.mMembers.size()>1);
    } else for (int k=1;k<=5;++k) {
        if (kind!=AllAssignedSquads && kind!=k) continue;
        if (auto* squad=platoon.GetSquad(ESquadClass(k))) issue(squad->Units(),squad->Size()>1);
    }
    return commands;
}

CUnitCommandList GuardPlatoon(CPlatoon& platoon,Unit& target,ESquadClass kind) {
    return Guard(platoon,{STITARGET_Entity,target.mConstant.mEntity,{}},kind);
}
CUnitCommandList GuardPlatoon(CPlatoon& platoon,const gpg::Vector3& goal,ESquadClass kind) {
    return Guard(platoon,{STITARGET_Position,{0xf0000000u},goal},kind);
}

void IssuePlatoonSelfDestruct(CPlatoon& platoon,ESquadClass kind) {
    platoon.mFlag12E=false;
    UnitSet selected;
    for (int k=SQUADCLASS_Attack;k<=SQUADCLASS_Scout;++k) {
        if (kind!=AllAssignedSquads && k!=kind) continue;
        auto* squad=platoon.GetSquad(ESquadClass(k));
        if (!squad) continue;
        auto members=squad->Units();
        for (auto* entity:members.mMembers) {
            auto* unit=static_cast<Unit*>(entity);
            if (unit && !unit->IsDead()) selected.Insert(unit);
        }
        squad->Remove(members);
    }
    SUnitCommand order(UNITCOMMAND_DestroySelf);
    UNIT_IssueCommand(*platoon.mSim,order,selected,false,UNIT_CanIssueCommand);
}

void PatrolPlatoon(CPlatoon& platoon,gpg::Vector3& goal) {
    auto& sim=SurfaceGoal(platoon,goal);
    auto members=platoon.Units();
    bool group=members.mMembers.size()>1;
    SUnitCommand order(group ? UNITCOMMAND_FormPatrol : UNITCOMMAND_Patrol);
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    if (group) order.SetFormation(0,ZeroQuaternionf(),1.f);
    UNIT_IssueCommand(sim,order,members,false,UNIT_CanIssueCommand);
}

CUnitCommandList AggressiveMovePlatoon(CPlatoon& platoon,gpg::Vector3& goal) {
    auto& sim=SurfaceGoal(platoon,goal);
    auto members=platoon.Units();
    SUnitCommand order(members.mMembers.size()>1 ? UNITCOMMAND_FormAggressiveMove : UNITCOMMAND_AggressiveMove);
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    order.SetFormation(0,ZeroQuaternionf(),1.f);
    CUnitCommandList commands;
    if (auto* c=UNIT_IssueCommand(sim,order,members,false,UNIT_CanIssueCommand)) commands.emplace_back(c);
    return commands;
}

CUnitCommandList MovePlatoonInRange(CPlatoon& platoon,const gpg::Vector3& target,float range) {
    auto p=PlatoonPosition(platoon);
    auto direction=target-p;
    draw::Normalize(direction);
    float sideX=direction.y*0.f-direction.z,sideZ=direction.x-direction.y*0.f;
    float spread=20.f;
    auto members=platoon.Units();
    for (auto* entry:members.mMembers) {
        auto* unit=static_cast<Unit*>(entry);
        if (!unit || unit->IsDead() || !unit->mNavigationAgent) continue;
        if (auto group=unit->mNavigationAgent->mGroup.lock()) {
            float radius=group->mUnknown58*1.5f;
            if (radius>spread) spread=radius;
            break;
        }
    }
    auto& sim=*platoon.mArmy->GetSim();
    if (!sim.mRandom || !sim.mMap) throw std::logic_error("missing platoon range movement services");
    auto& rng=sim.mRandom->mTwister;
    float dx=p.x-target.x,dz=p.z-target.z;
    double distance=std::sqrt(double(dz*dz+dx*dx));
    // The x87 upper endpoint keeps the square root at full precision.
    float lateral=float(rng.Unit()*(2.*spread)-spread);
    float low=float(distance)-range+5.f;
    float forward=float(rng.Unit()*(distance-5.-low)+low);
    auto cell=TruncatedCell({sideX*lateral+p.x+direction.x*forward,0,
                             sideZ*lateral+p.z+direction.z*forward});
    if (!AdjustPathCell(sim,PlatoonPathMove(platoon),cell,0xfe,20)) return {};
    auto point=WorldSurfacePoint(*sim.mMap,cell);
    return MovePlatoon(platoon,point,false,false,SQUADCLASS_Attack,false);
}

namespace {
void IssueAttack(CUnitCommandList& commands,CPlatoon& platoon,const UnitSet& members,
                 Entity& target,bool clear) {
    bool group=members.mMembers.size()>1;
    SUnitCommand order(group ? UNITCOMMAND_FormAttack : UNITCOMMAND_Attack);
    order.mTarget={STITARGET_Entity,target.mConstant.mEntity,{}};
    if (group) order.SetFormation(0,ZeroQuaternionf(),1.f);
    if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,clear,UNIT_CanIssueCommand))
        commands.emplace_back(c);
}
} // namespace

CUnitCommandList AttackPlatoon(CPlatoon& platoon,Entity& target,bool clear,ESquadClass kind) {
    CUnitCommandList commands;
    auto issue=[&](const UnitSet& members) { IssueAttack(commands,platoon,members,target,clear); };
    if (!platoon.mTextBC.empty()) issue(platoon.Units());
    else for (auto k:{SQUADCLASS_Attack,SQUADCLASS_Artillery}) {
        if (kind!=AllAssignedSquads && kind!=k) continue;
        if (auto* squad=platoon.GetSquad(k)) issue(squad->Units());
    }
    return commands;
}

CUnitCommandList AttackPlatoon(CPlatoon& platoon,Entity& target,ESquadClass kind) {
    return AttackPlatoon(platoon,target,false,kind);
}

CUnitCommandList AttackPlatoonAtRange(CPlatoon& platoon,Entity& target,float range) {
    CUnitCommandList commands;
    for (auto kind:{SQUADCLASS_Attack,SQUADCLASS_Artillery}) {
        auto* squad=platoon.GetSquad(kind);
        if (!squad) continue;
        UnitSet selected;
        auto members=squad->Units();
        for (auto* entry:members.mMembers) {
            auto* unit=static_cast<Unit*>(entry);
            auto* weapon=unit && unit->mAttacker?unit->mAttacker->PrimaryWeapon():nullptr;
            float radius=weapon && weapon->CanTarget(&target)?weapon->mAttributes.mMaxRadius:0.f;
            if (unit && radius>=range) selected.Insert(unit);
        }
        // The short-range partition is discarded, even for a mixed squad.
        IssueAttack(commands,platoon,selected,target,false);
    }
    return commands;
}

CUnitCommandList AttackPlatoon(CPlatoon& platoon,const gpg::Vector3& position) {
    CUnitCommandList commands;
    for (auto kind:{SQUADCLASS_Attack,SQUADCLASS_Artillery}) {
        auto* squad=platoon.GetSquad(kind);
        if (!squad) continue;
        auto members=squad->Units();
        SUnitCommand order(UNITCOMMAND_Attack);
        order.mTarget={STITARGET_Position,{0xf0000000u},position};
        if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,false,UNIT_CanIssueCommand))
            commands.emplace_back(c);
    }
    return commands;
}

namespace {
template<class F> void VisitAssigned(CPlatoon& platoon,F visit) {
    for (int k=SQUADCLASS_Attack;k<=SQUADCLASS_Scout;++k) {
        auto* squad=platoon.GetSquad(ESquadClass(k));
        if (!squad) continue;
        auto members=squad->Units();
        for (auto* entity:members.mMembers) {
            auto* unit=static_cast<Unit*>(entity);
            if (unit && !unit->IsDead() && !unit->IsBeingBuilt()) visit(*unit);
        }
    }
}

CUnitCommandList TransportOrder(CPlatoon& platoon,const UnitSet& members,
                                EUnitCommandType type,const SSTITarget& target) {
    CUnitCommandList result;
    if (members.mMembers.empty()) return result;
    SUnitCommand order(type);
    order.mTarget=target;
    if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,members,false,UNIT_CanIssueCommand))
        result.emplace_back(c);
    return result;
}

CUnitCommandList Unload(CPlatoon& platoon,const EntityCategory* cargo,gpg::Vector3& goal) {
    UnitSet members;
    VisitAssigned(platoon,[&](Unit& carrier) {
        if (!carrier.HasCategory("TRANSPORTATION") && !carrier.HasCategory("CARRIER")) return;
        if (cargo) {
            bool found=false;
            for (auto& child:EntityChildren(carrier)) {
                auto* unit=child.Get() ? child.Get()->AsUnit():nullptr;
                if (unit && cargo->mSet.Contains(unsigned(unit->GetUnitBlueprint()->mBlueprintOrdinal))) {
                    members.Insert(unit);
                    found=true;
                }
            }
            if (!found) return;
        }
        members.Insert(&carrier);
    });
    if (members.mMembers.empty()) return {};
    auto cell=TruncatedCell(goal);
    if (AdjustPathCell(*platoon.mSim,PlatoonPathMove(platoon),cell,254,10)) {
        goal.x=float(cell.x);
        goal.z=float(cell.z);
    }
    return TransportOrder(platoon,members,
        cargo ? UNITCOMMAND_TransportUnloadSpecificUnits:UNITCOMMAND_TransportUnloadUnits,
        {STITARGET_Position,{0xf0000000u},goal});
}
} // namespace

CUnitCommandList FerryPlatoon(CPlatoon& platoon,gpg::Vector3& goal) {
    SurfaceGoal(platoon,goal);
    UnitSet members;
    VisitAssigned(platoon,[&](Unit& unit) {
        if (unit.HasCategory("TRANSPORTATION")) members.Insert(&unit);
    });
    return TransportOrder(platoon,members,UNITCOMMAND_Ferry,{STITARGET_Position,{0xf0000000u},goal});
}

CUnitCommandList UnloadPlatoon(CPlatoon& platoon,const EntityCategory& cargo,gpg::Vector3& goal) {
    SurfaceGoal(platoon,goal);
    return Unload(platoon,&cargo,goal);
}

CUnitCommandList UnloadAllPlatoon(CPlatoon& platoon,gpg::Vector3& goal) {
    // Only the category-specific overload samples the surface height.
    return Unload(platoon,nullptr,goal);
}

CUnitCommandList UseFerryBeacon(CPlatoon& platoon,const EntityCategory& cargo,Unit& beacon) {
    UnitSet members;
    VisitAssigned(platoon,[&](Unit& unit) {
        if (unit.HasUnitMotion() && cargo.mSet.Contains(unsigned(unit.GetUnitBlueprint()->mBlueprintOrdinal)))
            members.Insert(&unit);
    });
    return TransportOrder(platoon,members,UNITCOMMAND_TransportLoadUnits,
                          {STITARGET_Entity,beacon.mConstant.mEntity,{}});
}

CUnitCommandList TeleportPlatoon(CPlatoon& platoon,const gpg::Vector3& goal,ESquadClass kind) {
    return Travel(platoon,goal,kind,UNITCOMMAND_Teleport);
}

CUnitCommandList JumpPlatoon(CPlatoon& platoon,const gpg::Vector3& goal) {
    return Travel(platoon,goal,AllAssignedSquads,UNITCOMMAND_Jump);
}
} // namespace Moho
