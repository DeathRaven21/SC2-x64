#include "CommandGroups.h"
#include "AiAttacker.h"
#include "CommandPath.h"
#include "CommandQueue.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include <algorithm>
#include <array>
#include <vector>

namespace Moho {
bool IAiAttacker::HasEnabledWeapon(unsigned mask) const {
    const unsigned count=WeaponCount();
    for (unsigned i=0;i<count;++i) {
        auto* weapon=WeaponAt(i);
        if (weapon && weapon->mEnabled && (weapon->mFlags7C&mask)) return true;
    }
    return false;
}

SOCellPos ClampPathCell(const PathGrid& grid,SOCellPos p) {
    auto clamp=[](int x,int origin,int extent) {
        if (x<=origin) return std::int16_t(origin+1);
        if (x-origin>extent-2) return std::int16_t(origin+extent-2);
        return std::int16_t(x);
    };
    return {clamp(p.x,grid.origin.x,grid.width),clamp(p.z,grid.origin.z,grid.height)};
}

bool SamePathRegion(const PathGrid& grid,SOCellPos& origin,SOCellPos& goal) {
    origin=ClampPathCell(grid,origin);
    auto region=grid.At(origin);
    if (region==0xff) return false;
    goal=ClampPathCell(grid,goal);
    return grid.At(goal)==region;
}

void ResizeCommandParticipants(std::vector<Unit*>& units,std::size_t count) { // 0x7f6bc0
    // Growth uses the number of live entries, including after a shrink.
    if (count>units.capacity())
        units.reserve(std::max(count,units.size()+units.size()/2));
    units.resize(count);
}

namespace {
using Participants=std::vector<Unit*>;

void Append(Participants& units,Unit* unit) {                                 // 0x7f5f70
    ResizeCommandParticipants(units,units.size()+1);
    units.back()=unit;
}

NavigationGroupPlanner& Planner(Sim& sim) {
    if (!sim.mGroupPlanner) throw std::logic_error("navigation group planner unavailable");
    return *sim.mGroupPlanner;
}

void Assign(Sim& sim,unsigned type,const Participants& units,bool queued) {    // 0x7f3850
    if (units.empty()) return;
    if (units.size()==1) return LeaveCommandGroup(*units.front());
    auto group=units.front()->mNavigationAgent->mGroup.lock();
    if (group && group->mAgentCount==units.size()) {
        bool same=true;
        for (auto* u:units) {
            if (u->mNavigationAgent->mGroup.lock()!=group) { same=false;break; }
        }
        if (same) {
            if (!queued) group->mFlags&=~1u;
            group->mType=std::uint8_t(type);
            return;
        }
    }
    auto weak=Planner(sim).CreateGroup();
    group=weak.lock();
    if (!group) throw std::logic_error("navigation group expired during creation");
    group->mType=std::uint8_t(type);
    for (auto* u:units) u->mNavigationAgent->JoinGroup(weak);
}

bool Connected(const PathGrid* grid,const NavigationAgent& agent,SOCellPos goal) {
    auto cell=agent.mCell;
    return grid && SamePathRegion(*grid,cell,goal);
}

void MergeLand(Participants& from,Participants& to,const PathGrid* grid,SOCellPos goal) { // 0x7f3a10
    std::size_t keep=0;
    for (auto* u:from) {
        auto* agent=u->mNavigationAgent;
        if (u->mVariable.mLayer==LAYER_Land && agent && Connected(grid,*agent,goal))
            Append(to,u);
        else from[keep++]=u;
    }
    from.resize(keep);
}

bool HasSingleOrder(const Unit* unit) {
    return unit && unit->mCommandQueue && unit->mCommandQueue->mCommands.size()<=1;
}

bool AllSingle(const CUnitCommand& front) {
    for (auto* e:front.mUnits.mMembers)
        if (!HasSingleOrder(e?e->AsUnit():nullptr)) return false;
    return true;
}
} // namespace

void LeaveCommandGroup(Unit& unit) {
    auto* agent=unit.mNavigationAgent;
    if (agent && agent->HasGroup()) Planner(*unit.mSim).LeaveGroup(*agent);
}

void FormCommandGroups(Unit& unit,CUnitCommand& cmd) {
    auto* current=unit.mNavigationAgent;
    if (cmd.mUnknown120 && (!current || current->HasGroup())) return;
    const auto& members=cmd.mUnits.mMembers;
    if (members.size()<=1) {
        // The x86 path assumes that an admitted order has a live participant.
        if (!members.empty() && members[0])
            if (auto* u=members[0]->AsUnit()) LeaveCommandGroup(*u);
        return;
    }

    cmd.mUnknown121=true;
    bool single=HasSingleOrder(&unit);
    if (auto* front=single?unit.mCommandQueue->Front():nullptr)
        if (AllSingle(*front)) cmd.mUnknown121=false;

    Sim& sim=*unit.mSim;
    auto goal=cmd.mTarget.Cell();
    auto* grids=sim.mPathGrids;
    auto* large=grids?grids->Regions(PMT_Land_Large_Water_Abyss):nullptr;
    auto* medium=grids?grids->Regions(PMT_Land_Medium):nullptr;
    bool land=sim.mWaterChecks && !PathWater(sim,goal.x,goal.z);
    auto type=cmd.mVariable.mType;
    bool splitAir=!single && (type==UNITCOMMAND_FormPatrol || type==UNITCOMMAND_FormAggressiveMove);

    auto tagFor=[&](const NavigationAgent& agent,bool canChange) {
        int tag=agent.mTag;
        if (canChange && land && tag==PMT_Land_Large_Water_Floor && Connected(large,agent,goal))
            tag=PMT_Land_Large_Water_Abyss;
        if (tag>=PMT_Count) throw std::out_of_range("command path movement type");
        return tag;
    };
    std::array<Participants,PMT_Count> groups;
    Participants air;
    int minTag=PMT_Count,maxTag=-1;
    for (auto* e:members) {
        auto* u=e?e->AsUnit():nullptr;
        auto* agent=u?u->mNavigationAgent:nullptr;
        if (!agent) continue;
        if (u->mUnknown9AF && splitAir && u->mAttacker && u->mAttacker->HasEnabledWeapon(1)) {
            Append(air,u);
            continue;
        }
        int tag=tagFor(*agent,!u->mUnknown9AF && u->mVariable.mLayer==LAYER_Land);
        if (tag<minTag) minTag=tag;
        if (tag>maxTag) maxTag=tag;
        Append(groups[tag],u);
    }
    if (!air.empty()) Assign(sim,PMT_Air,air,cmd.mUnknown121);
    if (cmd.mUnknown120) {
        int tag=tagFor(*current,true);
        if (groups[tag].size()>1) Assign(sim,tag,groups[tag],cmd.mUnknown121);
        return;
    }

    if (minTag!=maxTag && minTag<2) {
        if (!groups[2].empty()) {
            MergeLand(groups[1],groups[2],large,goal);
            MergeLand(groups[0],groups[2],large,goal);
        } else if (!groups[1].empty()) MergeLand(groups[0],groups[1],medium,goal);
    }
    for (int tag=minTag;tag<=maxTag;++tag) Assign(sim,tag,groups[tag],cmd.mUnknown121);
    cmd.mUnknown120=true;
}
} // namespace Moho
