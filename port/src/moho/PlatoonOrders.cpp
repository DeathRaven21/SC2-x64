#include "PlatoonOrders.h"
#include "AiAttacker.h"
#include "DrawMath.h"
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
            issue(selected,false,-1);
        }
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

CUnitCommandList TeleportPlatoon(CPlatoon& platoon,const gpg::Vector3& goal,ESquadClass kind) {
    return Travel(platoon,goal,kind,UNITCOMMAND_Teleport);
}

CUnitCommandList JumpPlatoon(CPlatoon& platoon,const gpg::Vector3& goal) {
    return Travel(platoon,goal,AllAssignedSquads,UNITCOMMAND_Jump);
}
} // namespace Moho
